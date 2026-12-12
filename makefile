BUILD_DIR ?= build
BUILD_TYPE ?= debug
BUILD_TARGET ?= native-gcc16.ini

.PHONY: all build test install clean docker-build

all: build test

# A temporary goal, until C++26 comes into widespread use 
build-now:
	@test -d $(BUILD_DIR) || meson setup $(BUILD_DIR) --buildtype=$(BUILD_TYPE) --native-file=$(BUILD_TARGET)
	meson compile -C $(BUILD_DIR)

build:
	@test -d $(BUILD_DIR) || meson setup $(BUILD_DIR) --buildtype=$(BUILD_TYPE)
	meson compile -C $(BUILD_DIR)

example:
	meson compile -C $(BUILD_DIR) args_parse_example
	./$(BUILD_DIR)/args_parse_example --help

test: build
	meson test -C $(BUILD_DIR) --print-errorlogs

install:
	meson install -C $(BUILD_DIR)

clean:
	@rm -rf $(BUILD_DIR)

docker-build:
	docker build -f docker/Dockerfile.builder -t $(PROJECT)-builder:latest .
	docker run --rm -v $(PWD):/src -w /src $(PROJECT)-builder:latest \
	    bash -c "meson setup build-docker --buildtype=$(BUILD_TYPE) && meson compile -C build-docker"
