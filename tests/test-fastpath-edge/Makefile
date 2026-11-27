PROJ_ROOT = ../..
include ${PROJ_ROOT}/Makefile.common

EXEC := test-fastpath-edge.out
SRC := test-fastpath-edge.cpp

debug perf dramsim3_integ: $(EXEC)

$(EXEC): $(SRC) $(DEPS)
	$(CXX) $< $(CXXFLAGS) -o $@

clean:
	$(RM) $(EXEC)
