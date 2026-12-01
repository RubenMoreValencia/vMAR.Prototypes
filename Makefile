CC ?= cc
CFLAGS ?= -std=c2x -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude
BUILD ?= build

.PHONY: all check clean
all: $(BUILD)/libvmar_prototypes.a $(BUILD)/test_pt_f1 $(BUILD)/emit_pt_f1 $(BUILD)/test_pt_f2 $(BUILD)/emit_pt_f2 $(BUILD)/test_pt_f3 $(BUILD)/emit_pt_f3 $(BUILD)/test_pt_f3_f2 $(BUILD)/emit_pt_f3_f2 $(BUILD)/generic_features $(BUILD)/telemetry_incremental

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/prototypes.o: src/prototypes.c include/vmar_prototypes/prototypes.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/calibration.o: src/calibration.c include/vmar_prototypes/calibration.h include/vmar_prototypes/prototypes.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/incremental.o: src/incremental.c include/vmar_prototypes/incremental.h include/vmar_prototypes/calibration.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/recalibration.o: src/recalibration.c include/vmar_prototypes/recalibration.h include/vmar_prototypes/incremental.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/libvmar_prototypes.a: $(BUILD)/prototypes.o $(BUILD)/calibration.o $(BUILD)/incremental.o $(BUILD)/recalibration.o
	ar rcs $@ $^

$(BUILD)/test_pt_f1: tests/test_pt_f1.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/emit_pt_f1: tests/emit_pt_f1.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/test_pt_f2: tests/test_pt_f2.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/emit_pt_f2: tests/emit_pt_f2.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/test_pt_f3: tests/test_pt_f3.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/emit_pt_f3: tests/emit_pt_f3.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/test_pt_f3_f2: tests/test_pt_f3_f2.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/emit_pt_f3_f2: tests/emit_pt_f3_f2.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/generic_features: examples/generic_features.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

$(BUILD)/telemetry_incremental: examples/telemetry_incremental.c $(BUILD)/libvmar_prototypes.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD)/libvmar_prototypes.a -lm -o $@

check: all
	$(BUILD)/test_pt_f1
	$(BUILD)/emit_pt_f1 > $(BUILD)/pt_f1_c.csv
	$(BUILD)/test_pt_f2
	$(BUILD)/emit_pt_f2 > $(BUILD)/pt_f2_c.csv
	$(BUILD)/test_pt_f3
	$(BUILD)/emit_pt_f3 > $(BUILD)/pt_f3_c.csv
	$(BUILD)/test_pt_f3_f2
	$(BUILD)/emit_pt_f3_f2 > $(BUILD)/pt_f3_f2_c.csv
	$(BUILD)/generic_features
	$(BUILD)/telemetry_incremental

clean:
	$(RM) $(BUILD)/test_pt_f1 $(BUILD)/emit_pt_f1 $(BUILD)/test_pt_f2 $(BUILD)/emit_pt_f2 $(BUILD)/test_pt_f3 $(BUILD)/emit_pt_f3 $(BUILD)/test_pt_f3_f2 $(BUILD)/emit_pt_f3_f2 $(BUILD)/generic_features $(BUILD)/telemetry_incremental $(BUILD)/prototypes.o $(BUILD)/calibration.o $(BUILD)/incremental.o $(BUILD)/recalibration.o $(BUILD)/libvmar_prototypes.a $(BUILD)/pt_f1_c.csv $(BUILD)/pt_f2_c.csv $(BUILD)/pt_f3_c.csv $(BUILD)/pt_f3_f2_c.csv
