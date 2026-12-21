#pragma once
#include <d3d11.h>

inline auto test_driver() noexcept -> D3D_DRIVER_TYPE
  {
  return GetEnvironmentVariableW(L"EDATM_TEST_WARP", nullptr, 0) ?
         D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE;
  }
