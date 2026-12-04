## Getting Started

### Required Tools
For detailed instructions, see [*Install dependencies*](https://docs.zephyrproject.org/4.4.0/develop/getting_started/index.html#install-dependencies) from Zephyr's Getting Started Guide.

* Windows (PowerShell):
    ```
    winget install Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
    ```

* Linux (Ubuntu):
    ```
    sudo apt install --no-install-recommends git cmake ninja-build gperf \
        ccache dfu-util device-tree-compiler wget python3-dev python3-venv python3-tk \
        xz-utils file make gcc gcc-multilib g++-multilib libsdl2-dev libmagic1
    ```

* Mac:
    ```
    brew install cmake ninja gperf python3 python-tk ccache qemu dtc libmagic wget openocd
    ```

### Workspace Initialization
1. Create a Python virtual environment: 
    ```
    python3 -m venv .venv
    ```

2. Activate the virtual environment:
    * Windows (PowerShell):
        ```
        .\.venv\Scripts\Activate.ps1
        ```

    * Linux/Mac:
        ```
        source .venv/bin/activate
        ```

3. Install west:
    ```
    pip install west
    ```

4. Initialize west:
    ```
    west init -m https://github.com/theta-machines/zephyr-bsp
    ```
    * Add `--mf west-minimal.yml` to pull in required modules only (not recommended for most users)

5. Update the packages:
    ```
    west update
    ```
    * Add `--narrow -o=--depth=1` to ignore Git history (optional, saves disk space)

6. Apply patches:
    ```
    west patch apply
    ```

7. Install Zephyr's Python dependencies:
    * Windows (PowerShell):
        ```
        python -m pip install @((west packages pip) -split ' ')
        ```
    
    * Linux/Mac:
        ```
        west packages pip --install
        ```

8. Run the following commands:
    ```
    west zephyr-export
    west sdk install -t arm-zephyr-eabi
    west blobs fetch thetamachines
    west blobs fetch hal_nxp --allow-regex 'IW416/.*'
    ```

### Blinking an LED
1. Build the `blinky` app:
    ```
    west build -p always -b g2_nano zephyr/samples/basic/blinky
    ```

2. Flash the board:
    ```
    west flash
    ```

> [!TIP]
> On Linux, if you get an "Access denied (insufficient permissions)" error, install pyOCD's udev rules, then unplug and replug the board:
>   ```
>   git clone --depth=1 https://github.com/pyocd/pyOCD /tmp/pyocd
>   sudo cp /tmp/pyocd/udev/*.rules /etc/udev/rules.d/
>   sudo udevadm control --reload-rules && sudo udevadm trigger
>   ```
