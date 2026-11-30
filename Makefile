CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -lm

TARGET = pbn
SRCS = main.c

all: $(TARGET)

$(TARGET) : $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)
	
clean:
	rm -rf $(TARGET)

.PHONY: all clean
