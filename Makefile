.PHONY: clean

CXX = clang++
CXXFLAGS = -std=c++23 
INCLUDE_DIRS = -I/opt/homebrew/Cellar/libcoap/4.3.5b/include -I.
LDFLAGS = -L/opt/homebrew/Cellar/libcoap/4.3.5b/lib
LDLIBS = -lcoap-3-openssl

TARGET = client
OBJ_DIR = build/obj
BIN_DIR = build/bin

$(BIN_DIR)/$(TARGET): $(OBJ_DIR)/$(TARGET).o
	$(CXX) $(LDFLAGS) $(OBJ_DIR)/$(TARGET).o -o $(BIN_DIR)/$(TARGET) $(LDLIBS)

$(OBJ_DIR)/$(TARGET).o: src/$(TARGET).cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -c src/$(TARGET).cpp -o $(OBJ_DIR)/$(TARGET).o

clean:
	rm $(OBJ_DIR)/*.o $(BIN_DIR)/$(TARGET)
