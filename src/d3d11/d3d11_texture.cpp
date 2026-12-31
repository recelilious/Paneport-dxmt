// Changed for Paneport on 2026-12-31: the first data of a 1D texture, and of a level of a 2D one that
// has a single row of texels or blocks, is read without its pitch.
#include "d3d11_texture.hpp"
#include "d3d11_resource.hpp"

namespace dxmt {

template <>
void InitializeTextureData(MTLD3D11Device *pDevice, WMT::Texture target,
                           const D3D11_TEXTURE3D_DESC1 &Desc,
                           const D3D11_SUBRESOURCE_DATA *subresources) {
  if (subresources == nullptr)
    return;
  uint32_t width = Desc.Width;
  uint32_t height = Desc.Height;
  uint32_t depth = Desc.Depth;
  for (uint32_t level = 0; level < Desc.MipLevels; level++) {
    target.replaceRegion({0, 0, 0}, {width, height, depth}, level, 0,
                         subresources[level].pSysMem,
                         subresources[level].SysMemPitch,
                         subresources[level].SysMemSlicePitch);
    width = std::max(1u, width >> 1);
    height = std::max(1u, height >> 1);
    depth = std::max(1u, depth >> 1);
  }
};

template <>
void InitializeTextureData(MTLD3D11Device *pDevice, WMT::Texture target,
                           const D3D11_TEXTURE2D_DESC1 &Desc,
                           const D3D11_SUBRESOURCE_DATA *subresources) {
  if (subresources == nullptr)
    return;
  uint32_t width = Desc.Width;
  uint32_t height = Desc.Height;
  for (uint32_t level = 0; level < Desc.MipLevels; level++) {
    uint32_t bytes_per_row = 0, bytes_per_image = 0, _;
    GetLinearTextureLayout(pDevice, Desc, level, bytes_per_row, bytes_per_image, _, false);
    // The pitch says where the next row is. For one row alone it means nothing and may be anything.
    const bool one_row = bytes_per_row != 0 && bytes_per_image == bytes_per_row;
    for (uint32_t slice = 0; slice < Desc.ArraySize; slice++) {
      auto idx = D3D11CalcSubresource(level, slice, Desc.MipLevels);
      const uint32_t pitch = one_row ? bytes_per_row : subresources[idx].SysMemPitch;
      if (pitch < bytes_per_row) {
        WARN("RowPitch provided ", pitch, ", expect at least ", bytes_per_row);
      }
      target.replaceRegion(
          {0, 0, 0}, {width, height, 1}, level, slice,
          subresources[idx].pSysMem,
          std::max(pitch, bytes_per_row), 0);
    }
    width = std::max(1u, width >> 1);
    height = std::max(1u, height >> 1);
  }
};

template <>
void InitializeTextureData(MTLD3D11Device *pDevice, WMT::Texture target,
                           const D3D11_TEXTURE1D_DESC &Desc,
                           const D3D11_SUBRESOURCE_DATA *subresources) {
  if (subresources == nullptr)
    return;
  uint32_t width = Desc.Width;
  for (uint32_t level = 0; level < Desc.MipLevels; level++) {
    for (uint32_t slice = 0; slice < Desc.ArraySize; slice++) {
      auto idx = D3D11CalcSubresource(level, slice, Desc.MipLevels);
      uint32_t bytes_per_row = 0, _, __;
      GetLinearTextureLayout(pDevice, Desc, level, bytes_per_row, _, __, false);
      target.replaceRegion(
          {0, 0, 0}, {width, 1, 1}, level, slice, subresources[idx].pSysMem,
          bytes_per_row, 0); // SysMemPitch means nothing for a 1D texture
    }
    width = std::max(1u, width >> 1);
  }
};

} // namespace dxmt