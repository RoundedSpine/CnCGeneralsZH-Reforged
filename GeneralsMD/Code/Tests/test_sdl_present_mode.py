#!/usr/bin/env python3
"""Exercise the production swapchain presentation policy with instrumented SDL boundaries."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

CODE = Path(__file__).resolve().parents[1]


class PresentMode(unittest.TestCase):
    def test_capabilities_failures_and_offscreen(self):
        frame = (CODE / 'GameEngineDevice/Source/PosixDevice/Render/SdlGpuFrame.cpp').read_text()
        method = 'bool SdlGpuFrame::Configure_Presentation(bool vsync)' + frame.split(
            'bool SdlGpuFrame::Configure_Presentation(bool vsync)', 1)[1].split(
                '\nSdlGpuFrame::~SdlGpuFrame()', 1)[0]
        helpers = (CODE / 'GameEngineDevice/Source/PosixDevice/Render/SdlPresentMode.h').read_text()
        helpers = helpers.replace('#include <SDL3/SDL_gpu.h>', '')
        helpers = helpers.replace('#pragma once', '')
        source = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
struct SDL_GPUDevice {};
struct SDL_Window {};
enum SDL_GPUPresentMode { SDL_GPU_PRESENTMODE_VSYNC, SDL_GPU_PRESENTMODE_IMMEDIATE };
constexpr int SDL_GPU_SWAPCHAINCOMPOSITION_SDR=0;
bool immediateSupported=true,immediateSetOk=true,vsyncSetOk=true;
unsigned queries=0,sets=0;
SDL_GPUPresentMode actual=SDL_GPU_PRESENTMODE_VSYNC;
bool SDL_WindowSupportsGPUPresentMode(SDL_GPUDevice*,SDL_Window*,SDL_GPUPresentMode mode){
    ++queries;assert(mode==SDL_GPU_PRESENTMODE_IMMEDIATE);return immediateSupported;
}
bool SDL_SetGPUSwapchainParameters(SDL_GPUDevice*,SDL_Window*,int composition,SDL_GPUPresentMode mode){
    ++sets;assert(composition==SDL_GPU_SWAPCHAINCOMPOSITION_SDR);
    if(mode==SDL_GPU_PRESENTMODE_IMMEDIATE&&!immediateSetOk)return false;
    if(mode==SDL_GPU_PRESENTMODE_VSYNC&&!vsyncSetOk)return false;
    actual=mode;return true;
}
struct SdlGpuFrame {
    SDL_GPUDevice device;SDL_Window window;
    SDL_GPUDevice *GpuDevice=&device;SDL_Window *Window=&window;
    bool PresentationKnown=true,VSync=true;
    bool Configure_Presentation(bool vsync);
};
'''
        program = source + helpers + method + r'''
int main(){
    unsigned cases=0;
    for(bool immediate:{false,true})for(bool enabled:{false,true}){
        immediateSupported=immediate;actual=SDL_GPU_PRESENTMODE_VSYNC;queries=sets=0;
        SdlGpuFrame frame;
        const bool expectedVsync=enabled||!immediate;
        assert(frame.Configure_Presentation(enabled));
        assert(frame.PresentationKnown&&frame.VSync==expectedVsync);
        assert(actual==(expectedVsync?SDL_GPU_PRESENTMODE_VSYNC:SDL_GPU_PRESENTMODE_IMMEDIATE));
        assert(queries==(enabled?0u:1u)&&sets==unsigned(!expectedVsync));
        assert(frame.Configure_Presentation(enabled));
        assert(queries==(enabled?0u:2u)&&sets==unsigned(!expectedVsync));
        ++cases;
    }

    immediateSupported=true;actual=SDL_GPU_PRESENTMODE_IMMEDIATE;queries=sets=0;
    SdlGpuFrame transition;transition.VSync=false;
    assert(transition.Configure_Presentation(true));
    assert(transition.VSync&&actual==SDL_GPU_PRESENTMODE_VSYNC&&queries==0&&sets==1);
    ++cases;

    immediateSetOk=false;vsyncSetOk=true;actual=SDL_GPU_PRESENTMODE_VSYNC;queries=sets=0;
    SdlGpuFrame fallback;
    assert(fallback.Configure_Presentation(false));
    assert(fallback.PresentationKnown&&fallback.VSync&&actual==SDL_GPU_PRESENTMODE_VSYNC&&sets==2);
    ++cases;

    vsyncSetOk=false;sets=queries=0;
    SdlGpuFrame retry;
    assert(!retry.Configure_Presentation(false));
    assert(!retry.PresentationKnown&&retry.VSync&&sets==2);
    immediateSetOk=true;vsyncSetOk=true;
    assert(retry.Configure_Presentation(false));
    assert(retry.PresentationKnown&&!retry.VSync&&actual==SDL_GPU_PRESENTMODE_IMMEDIATE&&sets==3);
    ++cases;

    SdlGpuFrame offscreen;offscreen.Window=nullptr;queries=sets=0;
    assert(offscreen.Configure_Presentation(false)&&offscreen.Configure_Presentation(true));
    assert(queries==0&&sets==0);
    ++cases;
    std::printf("%u presentation cases passed\n",cases);
}
'''
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'test.cpp').write_text(program)
            exe = root / 'present'
            subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-Wall', '-Wextra',
                            '-fsanitize=address,undefined', '-fno-omit-frame-pointer',
                            str(root / 'test.cpp'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn('8 presentation cases passed', result.stdout)
            self.assertIn('immediate presentation unavailable; restored VSync', result.stderr)


if __name__ == '__main__':
    unittest.main()
