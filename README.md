# Ultrasound Mixed Reality Demo

# Prerequisites
1. Install the python environment via the `environment.yml` file in the root directory.
2. Install the following Plugins manually by downloading and unzipping the following plugins inside /Plugins (Create this folder at root if it doesn't exist)
    1. UDP-Unreal: https://github.com/getnamo/UDP-Unreal
    2. Socket-IO Client: https://github.com/getnamo/SocketIOClient-Unreal
    3. Ultraleap: https://github.com/ultraleap/UnrealPlugin/releases/download/v5.0.0/UltraleapTracking_ue5_1-5.0.0.zip
        - **Though built for Unreal 5.1, it should still work with Unreal 5.3**
        - **To be able to build the game properly, you MUST change `EngineVersion` to `"5.3.0"` in `UltraleapTracking.uplugin` in the plugin's root folder**
    4. Varjo OpenXR: https://developer.varjo.com/downloads#unreal-developer-assets
        - **This can be installed either from the unreal marketplace or manually**

# Overview
The level setup with assets for Ultrasound Mixed Reality is located at

**Content/Maps/MRI_AR_Level**

The point cloud expects a datastream over UDP on `127.0.0.1:9999`, see `load_npy_udp.py` for details.
