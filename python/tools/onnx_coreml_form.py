import pathlib
import tempfile

import numpy as np
import onnx
from onnx import TensorProto, helper, numpy_helper

from onnx_float16 import ConvertToFloat16

kQuantizedOpset = 21
kMinimumWeightElements = 4096
kInt8Levels = 127
kMinimumScale = 1e-8
kNegatedTypes = {TensorProto.FLOAT16: np.float16, TensorProto.FLOAT: np.float32}


def ConvertToCoreMlForm(source: pathlib.Path, target: pathlib.Path, fixed_dimensions: dict = None,
                        float16_inputs: tuple = (), float16_outputs: tuple = (),
                        is_int8_weights: bool = True) -> dict:
    """Writes the CoreML form of the float32 graph `source` to `target`; returns the rewrite
    counts. Without int8 weights the graph stays float16 at its opset (small graphs)."""
    print(f"[export] CoreML form of {source.name}", flush=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as work:
        work = pathlib.Path(work)
        if fixed_dimensions:
            model = onnx.load(str(source))
            FixDimensions(model, fixed_dimensions)
            source = work / "fixed.onnx"
            onnx.save(model, str(source))
            del model
        basic = work / "basic.onnx"
        _OptimizeBasic(source, basic)
        model = onnx.load(str(basic))
        _KeepUsedDomains(model)
        counts = RewriteForCoreMl(model)
        rewritten = work / "rewritten.onnx"
        onnx.save(model, str(rewritten))
        del model
        ConvertToFloat16(rewritten, float16_inputs=float16_inputs,
                         float16_outputs=float16_outputs)
        model = onnx.load(str(rewritten))
        if is_int8_weights:
            model = onnx.version_converter.convert_version(model, kQuantizedOpset)
            counts["int8_weights"] = QuantizeWeights(model)
        onnx.checker.check_model(model)
        onnx.save(model, str(target))
    print(f"[export] {target.name}: CoreML form {counts} "
          f"({target.stat().st_size / 1e6:.1f} MB)", flush=True)
    return counts


def FixDimensions(model: onnx.ModelProto, sizes: dict) -> None:
    """Gives the named dynamic axes of the graph inputs and outputs fixed sizes."""
    for value in [*model.graph.input, *model.graph.output]:
        for dim in value.type.tensor_type.shape.dim:
            size = sizes.get(dim.dim_param)
            if size is not None:
                dim.ClearField("dim_param")
                dim.dim_value = int(size)
    del model.graph.value_info[:]


def _OptimizeBasic(source: pathlib.Path, target: pathlib.Path) -> None:
    import onnxruntime
    options = onnxruntime.SessionOptions()
    options.graph_optimization_level = onnxruntime.GraphOptimizationLevel.ORT_ENABLE_BASIC
    options.optimized_model_filepath = str(target)
    onnxruntime.InferenceSession(str(source), options, providers=["CPUExecutionProvider"])


def _KeepUsedDomains(model: onnx.ModelProto) -> None:
    """The optimized model imports every ONNX Runtime domain; keep the ones the nodes use."""
    used = {node.domain for node in model.graph.node} | {""}
    kept = [entry for entry in model.opset_import if entry.domain in used]
    del model.opset_import[:]
    model.opset_import.extend(kept)


def _StaticShapes(model: onnx.ModelProto) -> dict:
    graph = onnx.shape_inference.infer_shapes(model, data_prop=True).graph
    shapes = {}
    for value in [*graph.input, *graph.value_info, *graph.output]:
        dims = value.type.tensor_type.shape.dim
        if dims and all(dim.HasField("dim_value") for dim in dims):
            shapes[value.name] = [dim.dim_value for dim in dims]
    return shapes


def RewriteForCoreMl(model: onnx.ModelProto) -> dict:
    """Steps 2-4 of the module docstring, in place; returns how many of each were rewritten."""
    graph = model.graph
    initializers = {tensor.name: tensor for tensor in graph.initializer}
    constants = {}
    for node in graph.node:
        if node.op_type == "Constant" and node.attribute and node.attribute[0].name == "value":
            constants[node.output[0]] = numpy_helper.to_array(node.attribute[0].t)

    def Constant(name):
        if name in initializers:
            return numpy_helper.to_array(initializers[name])
        return constants.get(name)

    consumers = {}
    for node in graph.node:
        for name in node.input:
            consumers.setdefault(name, []).append(node)
    outputs = {output.name for output in graph.output}
    added = []

    def AddConstant(name, value):
        added.append(numpy_helper.from_array(value, name))
        return name

    counts = {"gemm_transposed": 0, "scalar_gather": 0, "rank6": 0}
    changed, nodes = set(), []
    for node in graph.node:
        if node.op_type == "Gemm" and node.input[1] in initializers:
            trans_b = next((a for a in node.attribute if a.name == "transB"), None)
            if trans_b is None or trans_b.i == 0:
                weight = numpy_helper.to_array(initializers[node.input[1]])
                node.input[1] = AddConstant(f"{node.output[0]}__weight_t", weight.T.copy())
                if trans_b is None:
                    node.attribute.append(helper.make_attribute("transB", 1))
                else:
                    trans_b.i = 1
                counts["gemm_transposed"] += 1
            nodes.append(node)
            continue
        if node.op_type == "Gather":
            indices = Constant(node.input[1])
            if indices is not None and indices.ndim == 0:
                axis = next((a.i for a in node.attribute if a.name == "axis"), 0)
                output = node.output[0]
                node.input[1] = AddConstant(f"{output}__index", indices.reshape(1))
                node.output[0] = f"{output}__unsqueezed"
                nodes.append(node)
                nodes.append(helper.make_node(
                    "Squeeze", [node.output[0], AddConstant(f"{output}__axes", np.array([axis]))],
                    [output], name=f"{output}__squeeze"))
                counts["scalar_gather"] += 1
                continue
        nodes.append(node)
        if node.op_type != "Reshape":
            continue
        shape = Constant(node.input[1])
        if shape is None or len(shape) != 6 or shape[0] != 1 or 0 in shape:
            continue
        users = consumers.get(node.output[0], [])
        if len(users) != 1 or users[0].op_type != "Transpose":
            continue
        transpose = users[0]
        perm = next((a for a in transpose.attribute if a.name == "perm"), None)
        if perm is None or perm.ints[0] != 0 or {node.output[0], transpose.output[0]} & outputs:
            continue
        # A 0 in a shape copies the input dimension at its index, which dropping axis 0 shifts.
        if any(user.op_type != "Reshape" or Constant(user.input[1]) is None
               or 0 in Constant(user.input[1]) for user in consumers.get(transpose.output[0], [])):
            continue
        node.input[1] = AddConstant(f"{node.output[0]}__shape5", shape[1:].astype(np.int64))
        perm.ints[:] = [axis - 1 for axis in perm.ints[1:]]
        changed.update([node.output[0], transpose.output[0]])
        counts["rank6"] += 1

    del graph.node[:]
    graph.node.extend(nodes)
    graph.initializer.extend(added)
    # Their recorded shapes no longer hold; ONNX Runtime infers them on load.
    kept = [value for value in graph.value_info if value.name not in changed]
    del graph.value_info[:]
    graph.value_info.extend(kept)
    _DropUnusedInitializers(graph)
    return counts


def ReplaceCpuOnlyOperators(model: onnx.ModelProto) -> dict:
    """Rewrites, in place, the operators the CoreML EP leaves on the CPU, each of which splits the
    CoreML partitions: a Gather of one constant index (CoreML takes a scalar index on data of rank
    4 or less; a shape is left alone, ONNX Runtime folds it at load) -> Slice + Squeeze, and Neg
    -> Mul by -1. Returns how many of each were rewritten."""
    graph = model.graph
    element_types = {value.name: value.type.tensor_type.elem_type
                     for value in onnx.shape_inference.infer_shapes(model).graph.value_info}
    initializers = {tensor.name: tensor for tensor in graph.initializer}
    constants = {node.output[0]: numpy_helper.to_array(node.attribute[0].t)
                 for node in graph.node
                 if node.op_type == "Constant" and node.attribute
                 and node.attribute[0].name == "value"}
    producers = {output: node for node in graph.node for output in node.output}
    counts = {"scalar_gather_to_slice": 0, "neg_to_mul": 0}
    added, nodes = [], []
    for node in graph.node:
        output = node.output[0]
        if node.op_type == "Gather":
            index = (numpy_helper.to_array(initializers[node.input[1]])
                     if node.input[1] in initializers else constants.get(node.input[1]))
            producer = producers.get(node.input[0])
            if (index is not None and index.ndim == 0
                    and (producer is None or producer.op_type != "Shape")):
                axis = next((a.i for a in node.attribute if a.name == "axis"), 0)
                start = int(index)
                end = start + 1 if start != -1 else np.iinfo(np.int64).max
                for suffix, value in (("starts", start), ("ends", end), ("axes", axis)):
                    added.append(numpy_helper.from_array(np.array([value], np.int64),
                                                         f"{output}__{suffix}"))
                nodes.append(helper.make_node(
                    "Slice", [node.input[0], f"{output}__starts", f"{output}__ends",
                              f"{output}__axes"], [f"{output}__slice"], name=f"{output}__slice"))
                nodes.append(helper.make_node("Squeeze", [f"{output}__slice", f"{output}__axes"],
                                              [output], name=f"{output}__squeeze"))
                counts["scalar_gather_to_slice"] += 1
                continue
        if node.op_type == "Neg" and element_types.get(node.input[0]) in kNegatedTypes:
            minus_one = np.array(-1, kNegatedTypes[element_types[node.input[0]]])
            added.append(numpy_helper.from_array(minus_one, f"{output}__minus_one"))
            nodes.append(helper.make_node("Mul", [node.input[0], f"{output}__minus_one"],
                                          [output], name=f"{output}__negate"))
            counts["neg_to_mul"] += 1
            continue
        nodes.append(node)
    del graph.node[:]
    graph.node.extend(nodes)
    graph.initializer.extend(added)
    return counts


def QuantizeWeights(model: onnx.ModelProto, includes_matmul: bool = False) -> int:
    """Step 6: float16 Gemm (transB=1) and Conv weights, and with `includes_matmul` the weights of
    MatMul (the [in, out] right operand) -> symmetric int8 per output channel behind
    DequantizeLinear; returns the count replaced."""
    graph = model.graph
    initializers = {tensor.name: tensor for tensor in graph.initializer}
    operators = ("Gemm", "Conv", "MatMul") if includes_matmul else ("Gemm", "Conv")
    users = {}
    for node in graph.node:
        if node.op_type not in operators or node.input[1] not in initializers:
            continue
        weight = initializers[node.input[1]]
        if weight.data_type == TensorProto.FLOAT16 and np.prod(weight.dims) >= kMinimumWeightElements:
            users.setdefault(node.input[1], []).append(node)
    dequantize_nodes, replaced = [], set()
    for name, nodes in users.items():
        weight = numpy_helper.to_array(initializers[name]).astype(np.float32)
        if any(node.op_type != nodes[0].op_type for node in nodes):
            continue
        axis = weight.ndim - 1 if nodes[0].op_type == "MatMul" else 0
        channels = np.moveaxis(weight, axis, 0).reshape(weight.shape[axis], -1)
        channel_maximum = np.abs(channels).max(axis=1)
        scale = np.maximum(channel_maximum / kInt8Levels, kMinimumScale).astype(np.float16)
        broadcast = [1] * weight.ndim
        broadcast[axis] = -1
        quantized = np.clip(np.round(weight / scale.astype(np.float32).reshape(broadcast)),
                            -kInt8Levels, kInt8Levels).astype(np.int8)
        graph.initializer.append(numpy_helper.from_array(quantized, f"{name}__int8"))
        graph.initializer.append(numpy_helper.from_array(scale, f"{name}__scale"))
        graph.initializer.append(numpy_helper.from_array(np.zeros(scale.shape, np.int8),
                                                         f"{name}__zero_point"))
        dequantize_nodes.append(helper.make_node(
            "DequantizeLinear", [f"{name}__int8", f"{name}__scale", f"{name}__zero_point"],
            [f"{name}__dequantized"], name=f"{name}__dequantize", axis=axis))
        for node in nodes:
            node.input[1] = f"{name}__dequantized"
        replaced.add(name)
    kept = dequantize_nodes + list(graph.node)
    del graph.node[:]
    graph.node.extend(kept)
    _DropUnusedInitializers(graph)
    return len(replaced)


def _DropUnusedInitializers(graph: onnx.GraphProto) -> None:
    used = {name for node in graph.node for name in node.input}
    used.update(output.name for output in graph.output)
    for index in reversed(range(len(graph.initializer))):
        if graph.initializer[index].name not in used:
            del graph.initializer[index]
