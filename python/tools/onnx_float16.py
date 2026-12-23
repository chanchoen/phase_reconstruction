from pathlib import Path

import onnx


def ConvertToFloat16(path: Path, float16_inputs: tuple = (), float16_outputs: tuple = (),
                     keeps_shape_arithmetic: bool = False) -> None:
    """Halves the weights while keeping float32 inputs and outputs, so callers are unaffected.

    Inputs and outputs named in `float16_inputs` / `float16_outputs` stay float16 instead, so
    tensors handed from one graph to the next skip the float32 round trip.

    `keeps_shape_arithmetic` leaves the nodes computed from shapes and constants alone in float32
    (ShapeArithmeticNodes): ONNX Runtime folds them at load once the session fixes the dynamic
    dimensions, which it cannot do in float16 (no CPU kernel for float16 Div or Sqrt). Left in
    float16 they reach the CoreML EP, whose ML Program compiler rejects the scalar divisions.

    `convert_float_to_float16` retypes tensors but leaves the `to` attribute of Cast nodes
    pointing at the old type, which ONNX Runtime rejects when it loads the graph.
    """
    from onnxconverter_common import float16

    print(f"[export] converting {path.name} to float16 (this takes a few minutes)", flush=True)
    keeps_float16_io = bool(float16_inputs or float16_outputs)
    model = onnx.load(str(path))
    kept = ShapeArithmeticNodes(model.graph) if keeps_shape_arithmetic else []
    if kept:
        print(f"[export] {path.name}: {len(kept)} shape arithmetic nodes stay float32", flush=True)
    model = float16.convert_float_to_float16(model, keep_io_types=not keeps_float16_io,
                                             node_block_list=kept)

    value_types = {value.name: value.type.tensor_type.elem_type
                   for value in list(model.graph.value_info) + list(model.graph.output)}
    for node in model.graph.node:
        if node.op_type != "Cast":
            continue
        target = value_types.get(node.output[0])
        if target not in (onnx.TensorProto.FLOAT, onnx.TensorProto.FLOAT16):
            continue
        for attribute in node.attribute:
            if attribute.name == "to":
                attribute.i = target

    if keeps_float16_io:
        RestoreFloatInputs(model, float16_inputs)
    RestoreFloatOutputs(model, float16_outputs)
    onnx.save(model, str(path))
    print(f"[export] {path.name}: float16", flush=True)


def ShapeArithmeticNodes(graph: onnx.GraphProto) -> list:
    """The names of the nodes whose inputs all come from Shape or Size nodes and constants,
    transitively (the size arithmetic of the dynamic dimensions), and of the nodes computed from
    constants alone."""
    constants = {initializer.name for initializer in graph.initializer}
    derived = set()
    names = []
    for node in graph.node:
        if node.op_type == "Constant":
            constants.update(node.output)
            continue
        if node.op_type in ("Shape", "Size"):
            derived.update(node.output)
            names.append(node.name)
            continue
        inputs = [name for name in node.input if name]
        if not inputs:
            continue
        if all(name in constants for name in inputs):
            constants.update(node.output)
            names.append(node.name)
        elif all(name in constants or name in derived for name in inputs):
            derived.update(node.output)
            names.append(node.name)
    return names


def RestoreFloatInputs(model: onnx.ModelProto, float16_inputs: tuple = ()) -> None:
    """Gives float16 graph inputs not named in `float16_inputs` a float32 type and a Cast."""
    graph = model.graph
    casts = []
    for graph_input in graph.input:
        tensor_type = graph_input.type.tensor_type
        if tensor_type.elem_type != onnx.TensorProto.FLOAT16 or graph_input.name in float16_inputs:
            continue
        half_name = graph_input.name + "_float16"
        for node in graph.node:
            node.input[:] = [half_name if name == graph_input.name else name for name in node.input]
        casts.append(onnx.helper.make_node("Cast", [graph_input.name], [half_name],
                                           to=onnx.TensorProto.FLOAT16))
        tensor_type.elem_type = onnx.TensorProto.FLOAT
    nodes = casts + list(graph.node)
    del graph.node[:]
    graph.node.extend(nodes)


def RestoreFloatOutputs(model: onnx.ModelProto, float16_outputs: tuple = ()) -> None:
    """Casts graph outputs that the converter left in float16 back to float32.

    `keep_io_types` misses outputs produced directly by some ops (TopK values, the decoder's
    upsampled masks); callers read every output as float32 unless it is named in
    `float16_outputs`.
    """
    graph = model.graph
    for output in graph.output:
        tensor_type = output.type.tensor_type
        if tensor_type.elem_type != onnx.TensorProto.FLOAT16 or output.name in float16_outputs:
            continue
        half_name = output.name + "_float16"
        for node in graph.node:
            node.output[:] = [half_name if name == output.name else name for name in node.output]
            node.input[:] = [half_name if name == output.name else name for name in node.input]
        graph.node.append(onnx.helper.make_node("Cast", [half_name], [output.name],
                                                to=onnx.TensorProto.FLOAT))
        tensor_type.elem_type = onnx.TensorProto.FLOAT
