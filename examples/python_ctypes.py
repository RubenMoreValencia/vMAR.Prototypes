"""Ejemplo autocontenido de Python -> vMAR.Prototypes C23 (sin paquetes externos).

Ejecutar desde la raíz del repositorio:
    python3 examples/python_ctypes.py --library build-python/libvmar_prototypes.dylib
En Linux, cambiar la extensión por .so. También acepta VMAR_PROTO_LIBRARY_PATH.
"""

import argparse
import ctypes as ct
import math
import os
from pathlib import Path


class Config(ct.Structure):
    _fields_ = [("struct_size", ct.c_size_t), ("feature_dim", ct.c_size_t),
                ("class_count", ct.c_size_t), ("class_ids", ct.POINTER(ct.c_uint32)),
                ("schema_id", ct.c_char_p), ("temperature", ct.c_double)]


class Dataset(ct.Structure):
    _fields_ = [("struct_size", ct.c_size_t), ("features", ct.POINTER(ct.c_double)),
                ("class_ids", ct.POINTER(ct.c_uint32)), ("sample_count", ct.c_size_t),
                ("feature_dim", ct.c_size_t), ("row_stride", ct.c_size_t),
                ("schema_id", ct.c_char_p)]


class Matrix(ct.Structure):
    _fields_ = [("struct_size", ct.c_size_t), ("features", ct.POINTER(ct.c_double)),
                ("sample_count", ct.c_size_t), ("feature_dim", ct.c_size_t),
                ("row_stride", ct.c_size_t), ("schema_id", ct.c_char_p)]


class Output(ct.Structure):
    _fields_ = [("struct_size", ct.c_size_t), ("distances", ct.POINTER(ct.c_double)),
                ("scores", ct.POINTER(ct.c_double)), ("normalized_scores", ct.POINTER(ct.c_double)),
                ("predicted_class_ids", ct.POINTER(ct.c_uint32)),
                ("tie_flags", ct.POINTER(ct.c_ubyte)),
                ("matrix_capacity", ct.c_size_t), ("row_capacity", ct.c_size_t)]


def run(library_path):
    lib = ct.CDLL(str(Path(library_path).resolve()))
    # Tipos explícitos: el puntero del modelo C es opaco para Python.
    lib.vmar_proto_fit_new.argtypes = [ct.POINTER(Config), ct.POINTER(Dataset),
                                       ct.POINTER(ct.c_void_p)]
    lib.vmar_proto_fit_new.restype = ct.c_int
    lib.vmar_proto_predict_batch.argtypes = [ct.c_void_p, ct.POINTER(Matrix),
                                              ct.POINTER(Output), ct.POINTER(ct.c_double),
                                              ct.c_size_t]
    lib.vmar_proto_predict_batch.restype = ct.c_int
    lib.vmar_proto_model_destroy.argtypes = [ct.c_void_p]
    lib.vmar_proto_model_destroy.restype = None

    classes = (ct.c_uint32 * 2)(10, 20)
    train_x = (ct.c_double * 8)(1, 1, 3, 1, 6, 5, 8, 5)
    train_y = (ct.c_uint32 * 4)(10, 10, 20, 20)
    schema = b"signals_v1"
    config = Config(ct.sizeof(Config), 2, 2, classes, schema, 1.0)
    dataset = Dataset(ct.sizeof(Dataset), train_x, train_y, 4, 2, 2, schema)
    model = ct.c_void_p()
    status = lib.vmar_proto_fit_new(ct.byref(config), ct.byref(dataset), ct.byref(model))
    if status != 0 or not model.value:
        raise RuntimeError(f"vmar_proto_fit_new: estado C23 {status}")

    try:
        query_x = (ct.c_double * 2)(2.5, 1.5)
        query = Matrix(ct.sizeof(Matrix), query_x, 1, 2, 2, schema)
        distances = (ct.c_double * 2)()
        scores = (ct.c_double * 2)()
        probabilities = (ct.c_double * 2)()
        predicted = (ct.c_uint32 * 1)()
        tie = (ct.c_ubyte * 1)()
        output = Output(ct.sizeof(Output), distances, scores, probabilities,
                        predicted, tie, 2, 1)
        workspace = (ct.c_double * 6)()  # Contrato: 3 * B * K.
        status = lib.vmar_proto_predict_batch(model, ct.byref(query),
                                               ct.byref(output), workspace, 6)
        if status != 0:
            raise RuntimeError(f"vmar_proto_predict_batch: estado C23 {status}")

        expected = 0.99326560643992023
        assert predicted[0] == 10, predicted[0]
        assert tie[0] == 0
        assert math.isclose(probabilities[0], expected, rel_tol=1e-12, abs_tol=1e-12)
        assert math.isclose(sum(probabilities), 1.0, abs_tol=1e-12)
        print(f"PT-P1 Python ctypes PASS: class={predicted[0]} "
              f"probability={probabilities[0]:.17g} tie={tie[0]}")
    finally:
        lib.vmar_proto_model_destroy(model)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", default=os.getenv("VMAR_PROTO_LIBRARY_PATH"),
                        help="Ruta a libvmar_prototypes.dylib (macOS) o .so (Linux)")
    args = parser.parse_args()
    if not args.library:
        parser.error("indique --library o VMAR_PROTO_LIBRARY_PATH")
    run(args.library)
