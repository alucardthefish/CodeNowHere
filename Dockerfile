FROM ubuntu:latest

RUN apt -y update && apt -y install g++ cmake

COPY . /usr/src/cnh

WORKDIR /usr/src/cnh

# linux_release.sh configures with -DBUILD_TESTING=OFF: the tests and GoogleTest are not built.
RUN ./linux_release.sh

RUN cmake --install release
