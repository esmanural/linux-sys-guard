FROM ubuntu:24.04

ENV PYTHONUNBUFFERED=1

# Install C compiler, Make, and Python dependencies
RUN apt-get update && apt-get install -y \
    gcc \
    make \
    python3 \
    python3-yaml \
    python3-requests \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . /app

# Compile the C collector binary
RUN make -C collector

CMD ["python3", "engine/analyzer.py"]