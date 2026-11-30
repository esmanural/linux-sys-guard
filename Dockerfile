FROM ubuntu:24.04

RUN apt-get update && apt-get install -y \
    gcc \
    make \
    python3 \
    python3-yaml \
    python3-requests \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . /app

RUN make -C collector

CMD ["python3", "engine/analyzer.py"]