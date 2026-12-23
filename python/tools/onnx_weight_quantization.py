from pathlib import Path

import numpy as np
import onnx
from onnx import TensorProto, helper, numpy_helper

kMinimumWeightElements = 4096
kInt8Levels = 127
kMinimumScale = 1e-8
kRuntimeZeroPrefix = "phasetransition_runtime_zero"
kRuntimeZeroUint8 = kRuntimeZeroPrefix + "_uint8"
kRuntimeZeroInt8 = kRuntimeZeroPrefix + "_int8"
kInt8ChannelAxes = {"matmul": 1, "conv": 0, "gather": 1}


def QuantizeWeights(path: Path) -> int:
    """Stores the float16 weights of a converted graph as int8; returns the count replaced."""
    print(f"[export] quantizing {path.name} weights to int8", flush=True)
    model = onnx.load(str(path))
    graph = model.graph
    consumers = _Consumers(graph)

    expansion_nodes, quantized_initializers, replaced_names = [], [], set()
    for initializer in graph.initializer:
        if initializer.data_type != TensorProto.FLOAT16 or initializer.name not in consumers:
            continue
        weight = numpy_helper.to_array(initializer)
        if weight.size < kMinimumWeightElements:
            continue
        role = _WeightRole(consumers[initializer.name], weight.ndim)
        if role not in kInt8ChannelAxes:
            continue
        nodes, initializers = _Int8Expansion(initializer.name, weight, kInt8ChannelAxes[role])
        expansion_nodes += nodes
        quantized_initializers += initializers
        replaced_names.add(initializer.name)

    zero_nodes, zero_initializers = _RuntimeZero(graph.input[0])
    kept_initializers = [initializer for initializer in graph.initializer
                         if initializer.name not in replaced_names]
    del graph.initializer[:]
    graph.initializer.extend(kept_initializers + quantized_initializers + zero_initializers)
    original_nodes = list(graph.node)
    del graph.node[:]
    graph.node.extend(zero_nodes + expansion_nodes + original_nodes)

    onnx.save(model, str(path))
    print(f"[export] {path.name}: {len(replaced_names)} weights quantized", flush=True)
    return len(replaced_names)


def _Consumers(graph: onnx.GraphProto) -> dict:
    consumers = {}
    for node in graph.node:
        for input_index, name in enumerate(node.input):
            consumers.setdefault(name, []).append((node, input_index))
    return consumers


def _WeightRole(uses: list, rank: int) -> str:
    roles = set()
    for node, input_index in uses:
        if node.op_type == "MatMul" and input_index == 1 and rank == 2:
            roles.add("matmul")
        elif node.op_type == "Conv" and input_index == 1:
            roles.add("conv")
        elif node.op_type == "Gather" and input_index == 0 and rank == 2:
            roles.add("gather")
        else:
            roles.add("shared")
    return roles.pop() if len(roles) == 1 else "shared"


def _Int8Expansion(name: str, weight: np.ndarray, channel_axis: int):
    values = weight.astype(np.float32)
    reduce_axes = tuple(axis for axis in range(values.ndim) if axis != channel_axis)
    scale_shape = [1] * values.ndim
    scale_shape[channel_axis] = -1
    scale = (np.maximum(np.abs(values).max(axis=reduce_axes), kMinimumScale).reshape(scale_shape)
             / kInt8Levels)
    levels = np.clip(np.round(values / scale), -kInt8Levels, kInt8Levels).astype(np.int8)

    prefix = name + "_int8"
    initializers = [numpy_helper.from_array(levels, prefix + "_levels"),
                    numpy_helper.from_array(scale.astype(np.float16), prefix + "_scale")]
    nodes = [
        helper.make_node("Add", [prefix + "_levels", kRuntimeZeroInt8], [prefix + "_live"]),
        helper.make_node("Cast", [prefix + "_live"], [prefix + "_fp16"], to=TensorProto.FLOAT16),
        helper.make_node("Mul", [prefix + "_fp16", prefix + "_scale"], [name]),
    ]
    return nodes, initializers


def _RuntimeZero(graph_input: onnx.ValueInfoProto):
    prefix = kRuntimeZeroPrefix
    nodes = [
        helper.make_node("Flatten", [graph_input.name], [prefix + "_flat"], axis=0),
        helper.make_node("Slice", [prefix + "_flat", prefix + "_begin", prefix + "_end",
                                   prefix + "_axis"], [prefix + "_first"]),
        helper.make_node("Cast", [prefix + "_first"], [prefix + "_first_float"],
                         to=TensorProto.FLOAT),
        helper.make_node("Mul", [prefix + "_first_float", prefix + "_factor"], [prefix + "_vector"]),
        helper.make_node("Reshape", [prefix + "_vector", prefix + "_scalar_shape"],
                         [prefix + "_float"]),
        helper.make_node("Cast", [prefix + "_float"], [kRuntimeZeroUint8], to=TensorProto.UINT8),
        helper.make_node("Cast", [prefix + "_float"], [kRuntimeZeroInt8], to=TensorProto.INT8),
    ]
    initializers = [
        numpy_helper.from_array(np.array([0], np.int64), prefix + "_begin"),
        numpy_helper.from_array(np.array([1], np.int64), prefix + "_end"),
        numpy_helper.from_array(np.array([1], np.int64), prefix + "_axis"),
        numpy_helper.from_array(np.array(0.0, np.float32), prefix + "_factor"),
        numpy_helper.from_array(np.array([], np.int64), prefix + "_scalar_shape"),
    ]
    return nodes, initializers
