PROJ_ROOT = ../..
include ${PROJ_ROOT}/Makefile.common

EXEC := test-thread-pool.out
SRC := test-thread-pool.cpp

debug perf dramsim3_integ: $(EXEC)

$(EXEC): $(SRC) $(DEPS) $(LIBPIMEVAL_PATH)/src/pimUtils.h
	$(CXX) $< -I$(LIBPIMEVAL_PATH)/src $(CXXFLAGS) -pthread -o $@

clean:
	$(RM) $(EXEC)
