"""What every exported graph carries: its metadata_props (with COREML_CACHE_KEY, the hash of the
graph, so the CoreML compile cache never serves a stale model) and the SHA-256 of a file for the
export manifest. Shared by the export tools of python/tools/."""

import hashlib
import pathlib

import onnx

# The CoreML EP's compile-cache key (onnxruntime coreml_provider_factory.h kCOREML_CACHE_KEY): at
# most 64 alphanumeric characters.
kCoreMlCacheKey = "COREML_CACHE_KEY"
kCoreMlCacheKeyLength = 32


def WriteMetadata(path: pathlib.Path, props: dict) -> None:
    """Replaces the graph's metadata_props with `props` and COREML_CACHE_KEY, the hash of the graph
    without its metadata (external data, if any, is untouched)."""
    model = onnx.load(str(path), load_external_data=False)
    del model.metadata_props[:]
    props = dict(props)
    props[kCoreMlCacheKey] = hashlib.sha256(
        model.SerializeToString(deterministic=True)).hexdigest()[:kCoreMlCacheKeyLength]
    for key, value in sorted(props.items()):
        entry = model.metadata_props.add()
        entry.key = key
        entry.value = value
    onnx.save(model, str(path))


def Sha256File(path: pathlib.Path, chunk_bytes: int = 8 << 20) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as stream:
        while chunk := stream.read(chunk_bytes):
            digest.update(chunk)
    return digest.hexdigest()
