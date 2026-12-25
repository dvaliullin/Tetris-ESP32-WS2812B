PORT   ?= /dev/ttyUSB0
BAUD   ?= 115200
TARGET ?= esp32

.PHONY: all build flash monitor run clean target help

all: build

# Если sdkconfig еще не создан — задаем чип автоматически
sdkconfig:
	idf.py set-target $(TARGET)

build: sdkconfig
	idf.py build

target:
	idf.py set-target $(TARGET)

flash:
	idf.py -p $(PORT) -b $(BAUD) flash

monitor:
	idf.py -p $(PORT) monitor

run:
	idf.py -p $(PORT) -b $(BAUD) flash monitor

clean:
	idf.py fullclean