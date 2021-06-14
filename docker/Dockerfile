ARG BASE_IMAGE=ubuntu:18.04
FROM ${BASE_IMAGE}

# setup environment
ENV DEBIAN_FRONTEND="noninteractive"
ENV LANG C.UTF-8
ENV LC_ALL C.UTF-8
ENV ROS_DISTRO melodic

WORKDIR /workdir

# setup timezone
RUN echo 'Etc/UTC' > /etc/timezone \
    && ln -s /usr/share/zoneinfo/Etc/UTC /etc/localtime \
    && apt-get update \
    && apt-get install -q -y --no-install-recommends tzdata \
    && rm -rf /var/lib/apt/lists/*

# install PGP deps
RUN apt-get update \
    && apt-get install -q -y --no-install-recommends dirmngr gnupg2 \
    && rm -rf /var/lib/apt/lists/*

# setup source
RUN echo "deb http://packages.ros.org/ros/ubuntu bionic main" > /etc/apt/sources.list.d/ros1-latest.list \
    && apt-key adv --keyserver hkp://keyserver.ubuntu.com:80 --recv-keys C1CF6E31E6BADE8868B172B4F42ED6FBAB17C654

RUN apt-get update \
    && apt-get install -y --no-install-recommends ros-melodic-desktop-full \
    && rm -rf /var/lib/apt/lists/*

RUN apt update \
    && apt install -y build-essential autoconf automake gdb libtool pkg-config git curl wget unzip neovim \
    libpython2.7-dev libpython3.6-dev \
    && apt install -y \
    g++ \
    libboost-all-dev \
    libevent-dev \
    libdouble-conversion-dev \
    libgoogle-glog-dev \
    libgflags-dev \
    libiberty-dev \
    liblz4-dev \
    liblzma-dev \
    libsnappy-dev \
    make \
    zlib1g-dev \
    binutils-dev \
    libjemalloc-dev \
    libssl-dev \
    libunwind-dev \
    && rm -rf /var/lib/apt/lists/*

RUN wget https://github.com/Kitware/CMake/releases/download/v3.20.2/cmake-3.20.2-linux-x86_64.tar.gz \
    && tar -xvf cmake-3.20.2-linux-x86_64.tar.gz -C /opt \
    && rm -rf *
ENV PATH="/opt/cmake-3.20.2-linux-x86_64/bin:${PATH}"

# install protobuf-v3.13.0
RUN wget https://github.com/protocolbuffers/protobuf/archive/refs/tags/v3.13.0.tar.gz \
    && tar xvf v3.13.0.tar.gz \
    && (cd protobuf-3.13.0 && ./autogen.sh && ./configure && make -j8 && make install) \
    && rm -rf * && ldconfig

# install abseil-cpp-20210324.0
RUN wget https://github.com/abseil/abseil-cpp/archive/refs/tags/20210324.0.tar.gz \
    && tar xvf 20210324.0.tar.gz \
    && (cd abseil-cpp-20210324.0 && cmake . -DABSL_RUN_TESTS=ON -DCMAKE_CXX_STANDARD=11 && make -j8 && make install)\
    && rm -rf * && ldconfig

# install fmt
RUN git clone --depth 1 https://github.com/fmtlib/fmt.git \
    && (cd fmt && mkdir _build && cd _build && cmake .. -DBUILD_SHARED_LIBS=ON && make -j8 && make install) \
    && rm -rf * && ldconfig
# install folly
RUN git clone --depth 1 https://github.com/facebook/folly \
    && (cd folly && mkdir _build && cd _build && cmake .. -DBUILD_SHARED_LIBS=ON && make -j8 && make install) \
    && rm -rf * && ldconfig

# install nlohmann/json
RUN git clone --depth 1 https://github.com/nlohmann/json.git \
    && (cd json && mkdir _build && cd _build && cmake .. && make -j8 && make install) \
    && rm -rf * && ldconfig

CMD [ "bash" ]
