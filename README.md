# mw

## Getting started

```shell
docker run -itd --name mw_build --network host -v$(pwd):/srcs/ docker.anyverse.work/library/isaac_ros/noble-ros2_jazzy-amd64 /bin/bash

colcon build --build-base .ws/build  --symlink-install

source .ws/install/setup.bash
```