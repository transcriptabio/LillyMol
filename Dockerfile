# builder stage
FROM python:3.11.8 AS build

RUN apt-get update && \
    apt-get upgrade -y && \
    apt-get install -y \
        cmake \
        golang \
        libblas-dev \
        liblapack-dev \
        npm \
        protobuf-compiler \
        xz-utils && \
    rm -rf /var/lib/apt/lists/*

RUN npm install -g @bazel/bazelisk && \
    npm cache clean --force

RUN pip install pandas scipy absl-py pybind11 protobuf

COPY . ./LillyMol

WORKDIR /LillyMol/src

# BUILD_NATIVE=0 keeps build_linux.sh from adding -march=native, which
# would target whatever CPU builds the image. The baseline ISA comes from
# src/.bazelrc instead.
#
# BUILD_PYTHON is deliberately absent. The runtime image ships no Python
# interpreter, so the bindings it builds could never be imported, and
# build_linux.sh runs the nanobind test suite whose failure fails the
# whole build. Note build_linux.sh tests `-v BUILD_PYTHON`, so the
# variable has to be unset — BUILD_PYTHON=0 would still enable it.
# BUILD_BDB is set explicitly because BUILD_PYTHON used to imply it.
ENV LILLYMOL_HOME=/LillyMol \
    BUILD_DIR=Linux \
    BUILD_BDB=1 \
    BUILD_GO=1 \
    BUILD_NATIVE=0

RUN ./build_linux.sh

# Remove executables currently not being used.
RUN ./uninstall.sh

# final stage
FROM python:3.11.8-slim AS final

RUN apt-get update && \
    apt-get upgrade -y && \
    apt-get install build-essential libgomp1 ruby-dev protobuf-compiler -y && \
    rm -rf /var/lib/apt/lists/*

RUN gem install google-protobuf -v 3.21.12

RUN pip install pandas scipy absl-py pybind11 protobuf

COPY --from=build /LillyMol /LillyMol

ENV LILLYMOL_HOME=/LillyMol \
    BUILD_DIR=Linux

WORKDIR /LillyMol
