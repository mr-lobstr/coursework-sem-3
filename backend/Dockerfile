FROM debian:stable-slim

ENV TERM=xterm
WORKDIR /app

COPY sources sources
COPY headers headers
COPY jwt-cpp jwt-cpp
COPY Makefile config_default.json ./

RUN apt update && apt install -y \
    make \
    g++ \
    libboost-system-dev \
    libboost-url-dev \
    libpqxx-dev \
    libpq-dev \
    libssl-dev \
    nlohmann-json3-dev

RUN make && rm -rf ./obj

EXPOSE 10000

CMD ["./backend"]