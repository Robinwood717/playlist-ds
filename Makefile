CC     = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = playlist_manager.exe
SRC    = src/projectDS.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	del /f $(TARGET) src\*.o src\*.exe 2>nul || true

.PHONY: all clean
