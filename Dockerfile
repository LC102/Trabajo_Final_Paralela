FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    openmpi-bin \
    libopenmpi-dev \
    g++ \
    openssh-server \
    iputils-ping \
    && rm -rf /var/lib/apt/lists/*

RUN mkdir /var/run/sshd && \
    ssh-keygen -t rsa -N "" -f /root/.ssh/id_rsa && \
    cp /root/.ssh/id_rsa.pub /root/.ssh/authorized_keys && \
    chmod 600 /root/.ssh/authorized_keys && \
    echo "StrictHostKeyChecking no" >> /etc/ssh/ssh_config && \
    echo "UserKnownHostsFile=/dev/null" >> /etc/ssh/ssh_config

WORKDIR /cluster
COPY percentiles_mpi.cpp /cluster/
COPY datos.txt /cluster/

RUN mpic++ -O3 percentiles_mpi.cpp -o percentiles_mpi

EXPOSE 22
CMD ["/usr/sbin/sshd", "-D"]
