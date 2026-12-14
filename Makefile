CC = gcc
CFLAGS = -Wall -Wextra -I/usr/include/stb
LDFLAGS = -lm

TARGET = pbn
SRCS = main.c kmeans.c rand.c pixel.c

all: $(TARGET)

$(TARGET) : $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)
	
clean:
	rm -rf $(TARGET)

.PHONY: all clean
