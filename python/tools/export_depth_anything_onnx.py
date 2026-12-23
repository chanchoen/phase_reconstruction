#!/usr/bin/env python3
"""Exports Depth Anything 3 Small to the one ONNX graph the engine runs (contract
`depth_anything_v1`) and writes the manifest the engine reads.

    depth_anything_3_small   image [views,3,height,width] (RGB in [0, 1]; the ImageNet
                             normalization is inside the graph)
                             -> depth [views,height,width] (relative z-depth),
                                confidence [views,height,width]

Every view is its own scene: the views of one run do not attend to each other and no pose goes in.
`views`, `height` and `width` are dynamic (height and width multiples of 14); the engine fixes all
three per session, which the DirectML graph compiler needs for the int8 weights.

The tracer turns every Python number computed from a shape into a constant, so the five places of
the official code that do so are replaced at export time by forms that stay tensors
(PrepareForExport). Four are exact; the position embedding is resampled by output size instead of
by scale factor, which changes the depth by well under one percent (Validate checks it against the
untouched code).

Two precisions, one per platform (--precision; the default is this machine's), as the SAM 3 export:
  int8-weights  DirectML and the CPU: float16 graph, the large weights int8 expanded by Cast/Mul
                behind a runtime zero (python/tools/onnx_weight_quantization.py).
  int8-qdq      macOS (CoreML): float16 graph whose shape arithmetic stays float32 (ONNX Runtime
                folds it at load once the engine fixes the three dimensions; in float16 it reaches
                the CoreML EP, whose ML Program compiler rejects it), the MatMul and Conv weights
                int8 behind constant DequantizeLinear that the engine folds at load
                (python/tools/onnx_coreml_form.py QuantizeWeights). The Cast/Mul expansion of
                int8-weights splits the CoreML partitions and runs slower than the CPU.
                The graph is also one CoreML partition: the camera token is written by Concat
                instead of the ScatterND of an indexed assignment (ConcatenateCameraToken), and
                the q/k/v Gathers and the rotary Negs become Slice + Squeeze and Mul
                (onnx_coreml_form.ReplaceCpuOnlyOperators); each was on the CPU and split the
                graph into 22 partitions. The engine runs CoreML sessions without MatMulAddFusion,
                whose Gemm puts every linear weight into the program text CoreML reads at each
                load (8 s); Validate does the same.

The model code is read from a source checkout at --source_commit (Apache-2.0), not from the
official package, whose metadata pins another torch and asks for packages the model itself never
imports. python/generators/depth_anything_generator.py runs it from the build and owns the values
the manifest records (model id, contract, export revision, source commit):

    uv run --group export python/tools/export_depth_anything_onnx.py
        --source build/models/depth_anything_3_source
        --checkpoint build/models/depth_anything_3_small.safetensors
        --output_dir build/Release/models/depth_anything
        --model_id depth_anything_3_small --contract depth_anything_v1 --export_revision 3
        --source_commit 3d835ec1a5802d64a8b8b15f817a1ab54809bfe4

Only the DA3-SMALL checkpoint is exported: it is Apache-2.0. The larger checkpoints of the same
code are CC BY-NC and must not be used.
"""

import argparse
import datetime
import importlib
import inspect
import json
import math
import pathlib
import sys
import textwrap
import time
import warnings

import numpy as np
import onnx
import torch
import torch.nn as nn

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from onnx_coreml_form import QuantizeWeights as QuantizeWeightsBehindDequantize  # noqa: E402
from onnx_coreml_form import ReplaceCpuOnlyOperators  # noqa: E402
from onnx_float16 import ConvertToFloat16  # noqa: E402
from onnx_model_metadata import Sha256File, WriteMetadata  # noqa: E402
from onnx_weight_quantization import QuantizeWeights  # noqa: E402

kSourceRepository = "https://github.com/ByteDance-Seed/Depth-Anything-3"
kConfigFile = "depth_anything_3/configs/da3-small.yaml"
kCheckpointPrefix = "model."
# The auxiliary head's unused levels have no weights in the checkpoint; the official loader skips
# them the same way.
kAbsentWeightPrefix = "head.scratch.output_conv2_aux."
kOpset = 17
kPatchSize = 14
kLongSide = 504
kViewsPerRun = 4
# Length of the rotary position table: pictures of up to 128 patches (1792 pixels) a side.
kMaxPatchesPerSide = 128
kImagenetMean = (0.485, 0.456, 0.406)
kImagenetStd = (0.229, 0.224, 0.225)
kPrecisions = ("int8-weights", "int8-qdq")
# DequantizeLinear with a float16 scale.
kQuantizedOpset = 21
# The engine's CoreML setting (infrastructure/onnx/inference_session_with_onnx_runtime.cc).
kCoreMlProviderOptions = {"ModelFormat": "MLProgram", "MLComputeUnits": "CPUAndGPU"}
kCoreMlSessionConfig = {"optimization.disable_specified_optimizers": "MatMulAddFusion"}
kMetadataPrefix = "phasetransition."
kManifestName = "manifest.json"
kManifestSchema = "phasetransition.model_export_manifest/1"
kInputName = "image"
kOutputNames = ["depth", "confidence"]
kViewsAxis = "views"
kHeightAxis = "height"
kWidthAxis = "width"
# (views, height, width) of the validation inputs: landscape, portrait and the engine's run size.
kProbeShapes = ((2, 336, 504), (1, 504, 336), (kViewsPerRun, 336, 504))
kProbeSeed = 0
# Most the exported depth may differ from the untouched PyTorch code (median relative difference).
kMaxMedianDifference = 0.005


class DepthWrapper(nn.Module):
    """image (N, 3, H, W) RGB in [0, 1] -> depth (N, H, W), confidence (N, H, W); N scenes of one
    view each."""

    def __init__(self, net: nn.Module):
        super().__init__()
        self.net = net
        self.register_buffer("mean", torch.tensor(kImagenetMean).view(1, 3, 1, 1))
        self.register_buffer("std", torch.tensor(kImagenetStd).view(1, 3, 1, 1))

    def forward(self, image):
        views = ((image - self.mean) / self.std)[:, None]
        features, _ = self.net.backbone(views, cam_token=None, export_feat_layers=[],
                                        ref_view_strategy="first")
        output = self.net.head(features, views.shape[-2], views.shape[-1], patch_start_idx=0)
        count, height, width = image.shape[0], image.shape[-2], image.shape[-1]
        return (output["depth"].reshape(count, height, width),
                output["depth_conf"].reshape(count, height, width))


def ImportModelCode(source: pathlib.Path) -> dict:
    """The modules of the checkout the export reads and patches, by short name."""
    sys.path.insert(0, str(source / "src"))
    names = {
        "cfg": "depth_anything_3.cfg",
        "dpt": "depth_anything_3.model.dpt",
        "dualdpt": "depth_anything_3.model.dualdpt",
        "vision_transformer": "depth_anything_3.model.dinov2.vision_transformer",
        "rope": "depth_anything_3.model.dinov2.layers.rope",
        "head_utils": "depth_anything_3.model.utils.head_utils",
    }
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        return {short: importlib.import_module(name) for short, name in names.items()}


def LoadNetwork(code: dict, source: pathlib.Path, checkpoint: pathlib.Path) -> nn.Module:
    from safetensors.torch import load_file

    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        config = code["cfg"].load_config(str(source / "src" / kConfigFile))
        network = code["cfg"].create_object(config)
    weights = {key[len(kCheckpointPrefix):]: value
               for key, value in load_file(str(checkpoint)).items()
               if key.startswith(kCheckpointPrefix)}
    missing, unexpected = network.load_state_dict(weights, strict=False)
    missing = [key for key in missing if not key.startswith(kAbsentWeightPrefix)]
    if missing or unexpected:
        raise RuntimeError(f"{checkpoint.name} does not fit {kConfigFile}: missing {missing[:5]}, "
                           f"unexpected {list(unexpected)[:5]}")
    return network.eval()


def GridPositions(self, batch_size, height, width, device):
    """PositionGetter without cartesian_prod (no ONNX form) and without its cache."""
    y = torch.arange(height, device=device).view(height, 1).expand(height, width)
    x = torch.arange(width, device=device).view(1, width).expand(height, width)
    return torch.stack([y, x], dim=-1).reshape(1, height * width, 2).expand(batch_size, -1,
                                                                             -1).clone()


def FixedFrequencyComponents(original):
    """The rotary table at its full length, so its size does not follow the traced picture."""
    def Components(self, dim, seq_len, device, dtype):
        return original(self, dim, kMaxPatchesPerSide + 1, device, dtype)

    return Components


def InterpolatePositionEncoding(self, x, w, h):
    """The position embedding at the patch grid of the picture, by output size (stays dynamic)."""
    position = self.pos_embed.float()
    class_position = position[:, 0]
    patch_position = position[:, 1:]
    dim = x.shape[-1]
    side = int(math.sqrt(self.pos_embed.shape[1] - 1))
    patch_position = nn.functional.interpolate(
        patch_position.reshape(1, side, side, dim).permute(0, 3, 1, 2), mode="bicubic",
        antialias=self.interpolate_antialias, size=(w // self.patch_size, h // self.patch_size))
    patch_position = patch_position.permute(0, 2, 3, 1).reshape(1, -1, dim)
    return torch.cat((class_position.unsqueeze(0), patch_position), dim=1).to(x.dtype)


def PlainInterpolate(x, size=None, scale_factor=None, mode="bilinear", align_corners=True):
    """custom_interpolate without its size test, which the tracer would freeze."""
    if size is None:
        return nn.functional.interpolate(x, scale_factor=scale_factor, mode=mode,
                                         align_corners=align_corners)
    return nn.functional.interpolate(x, size=size, mode=mode, align_corners=align_corners)


def ConcatenateCameraToken(vision_transformer, source_commit: str) -> None:
    """CoreML form: `x[:, :, 0] = cam_token` traces to a ScatterND, which the CoreML EP leaves on
    the CPU; the same values by Concat. The aliased local_x it also writes is replaced in the same
    block before any output reads it (alt_start is even)."""
    model = vision_transformer.DinoVisionTransformer
    text = textwrap.dedent(inspect.getsource(model._get_intermediate_layers_not_chunked))
    before = "x[:, :, 0] = cam_token"
    if before not in text:
        raise RuntimeError(f"the checkout is not {source_commit[:8]}: "
                           f"_get_intermediate_layers_not_chunked has no '{before}'")
    text = text.replace(before, "x = torch.cat([cam_token[:, :, None], x[:, :, 1:]], dim=2)")
    scope = {}
    exec(text, vars(vision_transformer), scope)
    model._get_intermediate_layers_not_chunked = scope["_get_intermediate_layers_not_chunked"]


def PrepareForExport(code: dict, precision: str, source_commit: str) -> None:
    """Replaces the five places where the official code turns a shape into a Python number, and
    for int8-qdq the camera token assignment (ConcatenateCameraToken)."""
    rope = code["rope"]
    rope.PositionGetter.__call__ = GridPositions
    rope.RotaryPositionEmbedding2D._compute_frequency_components = FixedFrequencyComponents(
        rope.RotaryPositionEmbedding2D._compute_frequency_components)
    code["vision_transformer"].DinoVisionTransformer.interpolate_pos_encoding = (
        InterpolatePositionEncoding)
    for module in (code["head_utils"], code["dualdpt"], code["dpt"]):
        module.custom_interpolate = PlainInterpolate
    # DualDPT._forward_impl: the output size through int() becomes a constant; integer division
    # stays dynamic.
    dualdpt = code["dualdpt"]
    text = textwrap.dedent(inspect.getsource(dualdpt.DualDPT._forward_impl))
    for side in ("h", "w"):
        before = f"{side}_out = int(p{side} * self.patch_size / self.down_ratio)"
        if before not in text:
            raise RuntimeError(f"the checkout is not {source_commit[:8]}: DualDPT._forward_impl "
                               f"has no '{before}'")
        text = text.replace(before, f"{side}_out = p{side} * self.patch_size // self.down_ratio")
    scope = {}
    exec(text, vars(dualdpt), scope)
    dualdpt.DualDPT._forward_impl = scope["_forward_impl"]
    if precision == "int8-qdq":
        ConcatenateCameraToken(code["vision_transformer"], source_commit)


def Probes() -> list:
    generator = torch.Generator().manual_seed(kProbeSeed)
    return [torch.rand(count, 3, height, width, generator=generator)
            for count, height, width in kProbeShapes]


def _ExportGraph(wrapper: nn.Module, probe: "torch.Tensor", path: pathlib.Path) -> None:
    print(f"[export] tracing {path.name}", flush=True)
    started = time.monotonic()
    image_axes = {0: kViewsAxis, 2: kHeightAxis, 3: kWidthAxis}
    map_axes = {0: kViewsAxis, 1: kHeightAxis, 2: kWidthAxis}
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        torch.onnx.export(wrapper, (probe,), str(path), input_names=[kInputName],
                          output_names=kOutputNames,
                          dynamic_axes={kInputName: image_axes,
                                        **{name: map_axes for name in kOutputNames}},
                          opset_version=kOpset, do_constant_folding=True, dynamo=False)
    print(f"[export] wrote {path.name} ({path.stat().st_size / 1e6:.1f} MB) in "
          f"{time.monotonic() - started:.1f} s", flush=True)


def DefaultPrecision() -> str:
    return "int8-qdq" if sys.platform == "darwin" else "int8-weights"


def WeightStorage(precision: str) -> str:
    return "int8" if precision == "int8-weights" else "int8-qdq"


def ConvertWeights(path: pathlib.Path, precision: str) -> None:
    print(f"[export] {precision}: float16 graph, int8 weights", flush=True)
    if precision == "int8-weights":
        ConvertToFloat16(path)
        print(f"[export] {QuantizeWeights(path)} weights stored as int8", flush=True)
        return
    ConvertToFloat16(path, keeps_shape_arithmetic=True)
    model = onnx.version_converter.convert_version(onnx.load(str(path)), kQuantizedOpset)
    count = QuantizeWeightsBehindDequantize(model, includes_matmul=True)
    rewritten = ReplaceCpuOnlyOperators(model)
    onnx.checker.check_model(model)
    onnx.save(model, str(path))
    print(f"[export] {count} weights stored as int8 behind DequantizeLinear, {rewritten}",
          flush=True)


def MetadataProps(identity: dict, checkpoint_sha256: str, precision: str) -> dict:
    props = {
        "contract_version": identity["contract"],
        "model_id": identity["model_id"],
        "precision": precision,
        "weight_storage": WeightStorage(precision),
        "source_commit": identity["source_commit"],
        "outputs": ",".join(kOutputNames),
        "patch_size": str(kPatchSize),
        "long_side": str(kLongSide),
        "views_per_run": str(kViewsPerRun),
        "normalization": "in graph: imagenet_rgb of an RGB input in [0, 1]",
        "checkpoint_sha256": checkpoint_sha256,
    }
    return {kMetadataPrefix + key: value for key, value in props.items()}


def Validate(path: pathlib.Path, probes: list, references: list, provider: str) -> dict:
    """onnx.checker, then every probe through ONNX Runtime with its three dimensions fixed and the
    engine's session settings (the CoreML EP as ML Program on the CPU and GPU without
    MatMulAddFusion, the DequantizeLinear weights folded at load); the depth must agree with the
    untouched PyTorch code."""
    import onnxruntime

    onnx.checker.check_model(str(path), full_check=False)
    runs = []
    for probe, reference in zip(probes, references):
        options = onnxruntime.SessionOptions()
        options.log_severity_level = 3
        for axis, size in zip((kViewsAxis, kHeightAxis, kWidthAxis),
                              (probe.shape[0], probe.shape[2], probe.shape[3])):
            options.add_free_dimension_override_by_name(axis, size)
        options.add_session_config_entry("session.disable_quant_qdq", "1")
        if provider == "CoreMLExecutionProvider":
            for key, value in kCoreMlSessionConfig.items():
                options.add_session_config_entry(key, value)
        session = onnxruntime.InferenceSession(str(path), options,
                                               providers=[ProviderEntry(provider),
                                                          "CPUExecutionProvider"])
        depth, confidence = session.run(kOutputNames, {kInputName: probe.numpy()})
        difference = np.abs(depth / reference[0].numpy() - 1.0)
        run = {"shape": list(probe.shape), "providers": session.get_providers(),
               "depth_median_difference": float(np.median(difference)),
               "depth_max_difference": float(difference.max()),
               "confidence_max_difference": float(np.abs(confidence - reference[1].numpy()).max())}
        print(f"[validate] {tuple(probe.shape)}: depth differs by "
              f"{run['depth_median_difference']:.4%} (median), "
              f"{run['depth_max_difference']:.4%} (max)", flush=True)
        if not run["depth_median_difference"] <= kMaxMedianDifference:
            raise RuntimeError(f"the exported depth differs from PyTorch by "
                               f"{run['depth_median_difference']:.4%} (median) on "
                               f"{tuple(probe.shape)}; the limit is {kMaxMedianDifference:.2%}")
        runs.append(run)
    return {"onnxruntime": onnxruntime.__version__, "provider": provider, "runs": runs}


def ProviderEntry(provider: str):
    if provider == "CoreMLExecutionProvider":
        return (provider, kCoreMlProviderOptions)
    return provider


def WriteManifest(identity: dict, graph: pathlib.Path, checkpoint: pathlib.Path,
                  checkpoint_sha256: str, validation: dict, precision: str) -> pathlib.Path:
    document = {
        "schema": kManifestSchema,
        "model_id": identity["model_id"],
        "contract": identity["contract"],
        "precision": precision,
        "export_revision": identity["export_revision"],
        "created": datetime.datetime.now().astimezone().isoformat(timespec="seconds"),
        "checkpoint": {"file": checkpoint.name, "size": checkpoint.stat().st_size,
                       "sha256": checkpoint_sha256},
        "source": {"code": f"{kSourceRepository}@{identity['source_commit']}"},
        "files": [{"name": identity["model_id"], "file": graph.name, "size": graph.stat().st_size,
                   "sha256": Sha256File(graph), "weight_storage": WeightStorage(precision)}],
        "validation": validation,
    }
    path = graph.parent / kManifestName
    path.write_text(json.dumps(document, indent=2) + "\n", encoding="utf-8")
    return path


def Main() -> int:
    parser = argparse.ArgumentParser(description="Export Depth Anything 3 Small to ONNX")
    parser.add_argument("--source", required=True,
                        help=f"checkout of {kSourceRepository} at --source_commit")
    parser.add_argument("--checkpoint", required=True, help="DA3-SMALL model.safetensors")
    parser.add_argument("--output_dir", required=True, help="directory for <model_id>.onnx")
    parser.add_argument("--model_id", required=True, help="the model id of the manifest and the graph's file name")
    parser.add_argument("--contract", required=True, help="the contract the engine reads the graph by")
    parser.add_argument("--export_revision", required=True, type=int,
                        help="raised when the exported graph changes for the same precision")
    parser.add_argument("--source_commit", required=True, help="the commit of the --source checkout")
    parser.add_argument("--precision", choices=kPrecisions, default=DefaultPrecision(),
                        help="int8-weights (DirectML, CPU) or int8-qdq (macOS CoreML)")
    arguments = parser.parse_args()
    identity = {"model_id": arguments.model_id, "contract": arguments.contract,
                "export_revision": arguments.export_revision, "source_commit": arguments.source_commit}
    source = pathlib.Path(arguments.source).resolve()
    checkpoint = pathlib.Path(arguments.checkpoint).resolve()
    out_dir = pathlib.Path(arguments.output_dir).resolve()
    if not checkpoint.is_file() or not (source / "src" / kConfigFile).is_file():
        print(f"[export] checkpoint or source not found: {checkpoint}, {source}")
        return 2
    started = time.monotonic()
    out_dir.mkdir(parents=True, exist_ok=True)
    # The manifest marks a complete export: removed first, written last.
    (out_dir / kManifestName).unlink(missing_ok=True)

    print(f"[export] hashing {checkpoint.name}", flush=True)
    checkpoint_sha256 = Sha256File(checkpoint)
    code = ImportModelCode(source)
    wrapper = DepthWrapper(LoadNetwork(code, source, checkpoint)).eval()
    probes = Probes()
    with torch.no_grad():
        references = [wrapper(probe) for probe in probes]
        PrepareForExport(code, arguments.precision, arguments.source_commit)
        path = out_dir / f"{arguments.model_id}.onnx"
        _ExportGraph(wrapper, probes[0], path)
    del wrapper

    ConvertWeights(path, arguments.precision)
    WriteMetadata(path, MetadataProps(identity, checkpoint_sha256, arguments.precision))

    import onnxruntime
    available = onnxruntime.get_available_providers()
    provider = next((name for name in ("DmlExecutionProvider", "CoreMLExecutionProvider")
                     if name in available), "CPUExecutionProvider")
    print(f"\n[validate] onnx.checker + ONNX Runtime {provider}", flush=True)
    validation = Validate(path, probes, references, provider)

    manifest = WriteManifest(identity, path, checkpoint, checkpoint_sha256, validation,
                             arguments.precision)
    print(f"\n[export] {manifest} ({time.monotonic() - started:.0f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(Main())
