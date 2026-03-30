CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude -Ithird_party/pugixml
LDFLAGS =

# Source files
CORE_SRCS = src/hex_helper.cpp src/token_data.cpp src/var8x.cpp src/prog8x.cpp \
            src/pic8x.cpp src/real_data.cpp src/real_list.cpp src/preprocessor.cpp \
            src/sprite.cpp src/bit_stream.cpp src/project.cpp
PUGI_SRC = third_party/pugixml/pugixml.cpp
MAIN_SRC = src/main.cpp

# Object files
CORE_OBJS = $(CORE_SRCS:.cpp=.o)
PUGI_OBJ = $(PUGI_SRC:.cpp=.o)
MAIN_OBJ = $(MAIN_SRC:.cpp=.o)
ALL_OBJS = $(CORE_OBJS) $(PUGI_OBJ) $(MAIN_OBJ)

TARGET = tokenide

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(ALL_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f $(ALL_OBJS) $(TARGET)

# Dependencies (auto-generated would be better, but this covers the basics)
src/hex_helper.o: include/tokenide/hex_helper.h
src/token_data.o: include/tokenide/token_data.h include/tokenide/trie.h include/tokenide/hex_helper.h
src/var8x.o: include/tokenide/var8x.h include/tokenide/hex_helper.h
src/prog8x.o: include/tokenide/prog8x.h include/tokenide/var8x.h include/tokenide/token_data.h
src/pic8x.o: include/tokenide/pic8x.h include/tokenide/var8x.h
src/real_data.o: include/tokenide/real_data.h
src/real_list.o: include/tokenide/real_list.h include/tokenide/real_data.h include/tokenide/var8x.h
src/preprocessor.o: include/tokenide/preprocessor.h
src/sprite.o: include/tokenide/sprite.h include/tokenide/hex_helper.h
src/bit_stream.o: include/tokenide/bit_stream.h
src/project.o: include/tokenide/project.h
src/main.o: include/tokenide/token_data.h include/tokenide/prog8x.h include/tokenide/preprocessor.h include/tokenide/sprite.h include/tokenide/project.h
