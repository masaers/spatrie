# ========================================================================
# Makefile
#
# Authors: Markus Saers <masaers@gmail.com>
# ========================================================================
#
# Settings
#

CXXFLAGS+=-Wall -pedantic -std=c++23 -g -O3 -I. -Ibuild/include
LDFLAGS=

PROG_NAMES=test_spatrie benchmark_spatrie
TEST_NAMES=


#
# Derived settings
#

# List of binaries that needs to be built
BIN_NAMES=$(PROG_NAMES) $(TEST_NAMES)

# Object files are c++ sources that do not result in stand alone binaries
OBJECTS=$(patsubst %.cpp,build/obj/%.o,$(filter-out $(BIN_NAMES:%=%.cpp),$(wildcard *.cpp)))
HEADERS=$(patsubst %.hpp,build/include/%.hpp,$(wildcard *.hpp))

#
# Targets
#

# Clear default suffix rules
.SUFFIXES :

.PRECIOUS : build/dep/%.d build/obj/%.o

all : binaries

binaries : $(HEADERS) $(BIN_NAMES:%=build/bin/%)

build/bin/% : build/obj/%.o $(OBJECTS)
	@mkdir -pv ${@D}
	$(CXX) $(LDFLAGS) $^ -o $@

build/obj/%.o : %.cpp
	@mkdir -pv ${@D}
	@mkdir -pv $(dir $(@:build/obj/%.o=build/dep/%.d))
	$(CXX) $(CXXFLAGS) -MM -MT '$@' $< > $(@:build/obj/%.o=build/dep/%.d)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/include/%.hpp : %.hpp
	@mkdir -pv ${@D}
	@cp -v $< $@

clean :
	@rm -rfv build/dep build/obj build/bin build/lib
	@rm -fv *~

cleaner : clean
	@rm -rfv build

-include $(wildcard build/dep/*.d)
