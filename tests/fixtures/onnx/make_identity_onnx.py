# /// script
# requires-python = ">=3.12"
# dependencies = ["onnx==1.17.0"]
# ///
"""Writes tests/fixtures/onnx/identity.onnx, the model of the infrastructure/onnx unit tests
(tests/unit/infrastructure/onnx/). ONNX Runtime cannot author models, so the file is generated once
with the `onnx` package and checked in; the tests need no Python. Rerun only to change the model:

    uv run tests/fixtures/onnx/make_identity_onnx.py

The graph has three Identity nodes, one per element type the engine exchanges with ONNX models:
  values_f32  float32 [batch, 4]  -> out_f32
  values_f16  float16 [2, 2]      -> out_f16
  values_i64  int64   [3]         -> out_i64
and two metadata_props. The output is deterministic
(no timestamps); the tests pin its BLAKE3 (onnx_test_support.h).
"""

import pathlib

import onnx
from onnx import TensorProto, helper

kOutput = pathlib.Path(__file__).resolve().parent / "identity.onnx"


def Main() -> None:
    inputs = [
        helper.make_tensor_value_info("values_f32", TensorProto.FLOAT, ["batch", 4]),
        helper.make_tensor_value_info("values_f16", TensorProto.FLOAT16, [2, 2]),
        helper.make_tensor_value_info("values_i64", TensorProto.INT64, [3]),
    ]
    outputs = [
        helper.make_tensor_value_info("out_f32", TensorProto.FLOAT, ["batch", 4]),
        helper.make_tensor_value_info("out_f16", TensorProto.FLOAT16, [2, 2]),
        helper.make_tensor_value_info("out_i64", TensorProto.INT64, [3]),
    ]
    nodes = [
        helper.make_node("Identity", ["values_f32"], ["out_f32"]),
        helper.make_node("Identity", ["values_f16"], ["out_f16"]),
        helper.make_node("Identity", ["values_i64"], ["out_i64"]),
    ]
    graph = helper.make_graph(nodes, "identity", inputs, outputs)
    model = helper.make_model(graph, producer_name="phasetransition-test",
                              opset_imports=[helper.make_opsetid("", 17)])
    model.ir_version = 8
    helper.set_model_props(model, {
        "phasetransition.contract_version": "test-1",
        "phasetransition.model_id": "identity",
    })
    onnx.checker.check_model(model)
    kOutput.write_bytes(model.SerializeToString())
    print(f"{kOutput} ({kOutput.stat().st_size} bytes)")


if __name__ == "__main__":
    Main()
