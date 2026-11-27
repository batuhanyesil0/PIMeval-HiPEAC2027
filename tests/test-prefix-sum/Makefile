PROJ_ROOT = ../..
include ${PROJ_ROOT}/Makefile.common

EXEC := test-prefix-sum.out
SRC := test-prefix-sum.cpp

debug perf dramsim3_integ: $(EXEC)

$(EXEC): $(SRC) $(DEPS) $(LIBPIMEVAL_PATH)/src/pimCmd.h
	$(CXX) $< -I$(LIBPIMEVAL_PATH)/src $(CXXFLAGS) -pthread -o $@

clean:
	$(RM) $(EXEC)
