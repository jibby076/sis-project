# Stage 1: build the application and the tests
FROM ubuntu:24.04 AS build
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       build-essential cmake pkg-config libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt .
COPY include include
COPY src src
COPY tests tests
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

# Stage 2: small runtime image
FROM ubuntu:24.04
RUN apt-get update \
    && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home sis
COPY --from=build /src/build/sis /usr/local/bin/sis
COPY --from=build /src/build/sis_tests /usr/local/bin/sis_tests
USER sis
CMD ["sleep", "infinity"]
