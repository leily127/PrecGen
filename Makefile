include Makefile.config

# Default plugin to build; extend PLUGINS if you want other *.cpp -> *.so
PLUGINS := TransformType CleanupUnused

SRCS    := $(addsuffix .cpp,$(PLUGINS))
OBJS    := $(SRCS:.cpp=.o)
SONAMES := $(SRCS:.cpp=.so)

.PHONY: all clean

all: $(SONAMES)

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

%.so: %.o
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(SHARED_LIB_OPT) -o $@ $<

clean:
	$(RM) $(OBJS) $(SONAMES)
