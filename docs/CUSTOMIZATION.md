# Customization

### Config file

- `DXMT_CONFIG_FILE=/xxx/dxmt.conf` Sets path to the configuration file. Check `dxmt.conf` in the project directory for reference.
- `DXMT_CONFIG="d3d11.preferredMaxFrameRate=30;"` Can be used to set config variables through the environment instead of a configuration file using the same syntax. `;` is used as a seperator.

### MetalFX Spatial Upscaling for Swapchain

Set environment variable `DXMT_METALFX_SPATIAL_SWAPCHAIN=1` to enable MetalFX spatial upscaler on output swapchain. By default it will double the output resolution. Set `d3d11.metalSpatialUpscaleFactor` to a value between 1.0 and 2.0 to change the scale factor.

Set `d3d11.metalSpatialUpscaleSize` to the size of the screen in pixels, such as `2622x1206`, to scale every back buffer to that size instead; the factor is then ignored. Width and height change places when the monitor is turned. Where MetalFX cannot scale (no support, a multisampled back buffer, a format it does not take), the log says why, and the image is stretched to the same size with bilinear filtering, or by the layer when it is multisampled.

### Metal Frame Pacing

`d3d11.preferredMaxFrameRate` can be set to enforce the application's frame pacing being controled by Metal. The value must be a factor of your display's refresh rate. (e.g. 15/30/40/60/120 is valid for a 120hz display).