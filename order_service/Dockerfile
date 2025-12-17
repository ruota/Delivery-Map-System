FROM debian:12

RUN apt-get update && apt-get install -y \
    g++ cmake make \
    libpqxx-dev libpq-dev \
    libcurl4-openssl-dev \
    libssl-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY CMakeLists.txt /app/
COPY third_party /app/third_party
COPY order_service/src /app/order_service/src

RUN mkdir -p build && cd build && \
    cmake .. && \
    make -j4

EXPOSE 8081

CMD ["./build/order_service"]
