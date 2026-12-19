#include "weather_audio.h"
#include <Windows.h>
#include <mmsystem.h>
#include <array>
#include <atomic>

namespace edworld {
namespace {
std::atomic<std::uint64_t> state{};
std::uint32_t byte(float value) noexcept {
  if(!std::isfinite(value)) return 0;
  return static_cast<std::uint32_t>(std::clamp(value,0.f,1.f)*255.f+.5f);
}

struct packet_t {
  std::array<std::int16_t,3840> samples{}; // 160 ms at 24 kHz
  WAVEHDR header{};
};

struct output_t {
  HWAVEOUT device{};
  std::array<packet_t,3> packets{};
  weather_synth_t synth{};
  DWORD retry_at{}, active_at{};

  bool open() noexcept {
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,weather_synth_t::rate,
                    weather_synth_t::rate*2,2,16,0};
    if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) return false;
    for(auto & packet:packets) {
      auto & h=packet.header;
      h={};
      h.lpData=reinterpret_cast<LPSTR>(packet.samples.data());
      h.dwBufferLength=static_cast<DWORD>(sizeof(packet.samples));
      if(waveOutPrepareHeader(device,&h,sizeof(h))!=MMSYSERR_NOERROR) {
        close();
        return false;
      }
    }
    return true;
  }

  void close() noexcept {
    if(!device) return;
    if(waveOutReset(device)!=MMSYSERR_NOERROR) return;
    for(auto & packet:packets) {
      auto & h=packet.header;
      if((h.dwFlags&WHDR_PREPARED) && waveOutUnprepareHeader(device,&h,sizeof(h))!=MMSYSERR_NOERROR)
        return;
    }
    if(waveOutClose(device)==MMSYSERR_NOERROR) {
      device=nullptr;
      synth={};
    }
  }
};
}

void submit_weather_audio(weather_sound_t mix) noexcept {
  auto const level=byte(mix.rain) | (byte(mix.ice)<<8) | (byte(mix.wind)<<16)
                   | (std::uint32_t(mix.listener)<<24);
  state.store((std::uint64_t(GetTickCount())<<32) | level,std::memory_order_relaxed);
}

void service_weather_audio() noexcept {
  static output_t output{};
  auto const sample=state.load(std::memory_order_relaxed);
  DWORD const now=GetTickCount();
  auto const recent=now-static_cast<DWORD>(sample>>32)<350u;
  // A paused or inactive game should not play weather in the background.
  DWORD foreground{};
  GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
  auto const level=recent && foreground==GetCurrentProcessId() ? static_cast<std::uint32_t>(sample) : 0u;
  auto const active=(level&0xffffffu)!=0;
  if(active) output.active_at=now;
  if(!active && (!output.device || now-output.active_at>500u)) {
    output.close();
    return;
  }
  if(!output.device && (!output.retry_at || now-output.retry_at>=5000u)) {
    output.retry_at=now;
    if(!output.open()) return;
  }
  if(!output.device) return;
  weather_sound_t target{float(level&255u)/255.f,float((level>>8)&255u)/255.f,
                         float((level>>16)&255u)/255.f,static_cast<weather_listener_t>((level>>24)&3u)};
  for(auto & packet:output.packets) {
    auto & h=packet.header;
    if(!(h.dwFlags&WHDR_PREPARED) || (h.dwFlags&WHDR_INQUEUE)) continue;
    for(auto & value:packet.samples) value=output.synth.sample(target);
    if(waveOutWrite(output.device,&h,sizeof(h))!=MMSYSERR_NOERROR) {
      output.close();
      output.retry_at=now;
      return;
    }
  }
}
}
