# /// script
# requires-python = ">=3.12"
# dependencies = ["onnx==1.17.0", "numpy==2.2.6"]
# ///
"""Writes tests/fixtures/onnx/matmul_add.onnx, the model of the CoreML MatMul + Add fusion test
(tests/unit/infrastructure/onnx/inference_session_with_onnx_runtime_test.cc). Generated once with
the `onnx` package and checked in; the tests need no Python. Rerun only to change the model:

    uv run tests/fixtures/onnx/make_matmul_add_onnx.py

    values  float32 [1, 8, 64]  -> MatMul by a constant [64, 64] weight, Add a constant [64] bias
                                -> out float32 [1, 8, 64]

Weight element (row, column) = ((row * 64 + column) mod 7 - 3) / 8, bias element i = -1 + 2 i / 63
(the test computes the expected output from the same rule). ONNX Runtime fuses the pair into a Gemm
unless the session turns MatMulAddFusion off. The output is deterministic; the tests pin nothing
else about it.
"""

import pathlib

import numpy as np
import onnx
from onnx import TensorProto, helper, numpy_helper

kOutput = pathlib.Path(__file__).resolve().parent / "matmul_add.onnx"
kSize = 64
kRows = 8


def Main() -> None:
    weight = ((np.arange(kSize * kSize).reshape(kSize, kSize) % 7) - 3).astype(np.float32) / 8
    bias = np.linspace(-1.0, 1.0, kSize, dtype=np.float32)
    graph = helper.make_graph(
        [helper.make_node("MatMul", ["values", "weight"], ["product"]),
         helper.make_node("Add", ["product", "bias"], ["out"])],
        "matmul_add",
        [helper.make_tensor_value_info("values", TensorProto.FLOAT, [1, kRows, kSize])],
        [helper.make_tensor_value_info("out", TensorProto.FLOAT, [1, kRows, kSize])],
        [numpy_helper.from_array(weight, "weight"), numpy_helper.from_array(bias, "bias")])
    model = helper.make_model(graph, producer_name="phasetransition-test",
                              opset_imports=[helper.make_opsetid("", 17)])
    model.ir_version = 8
    onnx.checker.check_model(model)
    kOutput.write_bytes(model.SerializeToString())
    print(f"{kOutput} ({kOutput.stat().st_size} bytes)")


if __name__ == "__main__":
    Main()
