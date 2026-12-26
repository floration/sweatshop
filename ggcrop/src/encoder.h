// Writes pictures and sound into an mp4, with the H.264 and AAC encoders in Windows. Linux has its own in linux\encoder.h
#pragma once
#include "cut.h"
#include "decode.h"
#include <mfreadwrite.h>
#include <codecapi.h>
#include <strmif.h>

struct Encoder {
    Ref<IMFSinkWriter> w;
    DWORD video = 0, sound = 0;
    const wchar_t* err = L"Windows' H.264 encoder did not start.";

    bool open(const std::wstring& path, const Plan& p, const Color& color, int soundHz) {
        Ref<IMFAttributes> at, settings;
        MFCreateAttributes(at.out(), 1);
        at->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4);
        if (FAILED(MFCreateSinkWriterFromURL(path.c_str(), 0, at.p, w.out()))) return false;

        UINT32 num = 30, den = 1;
        MFAverageTimePerFrameToFrameRate((UINT64)llround(1e7 / p.fps), &num, &den);
        auto out = videoType(MFVideoFormat_H264, p.w, p.h, num, den, MFVideoInterlace_Progressive);
        auto in = videoType(MFVideoFormat_NV12, p.w, p.h, num, den, MFVideoInterlace_Progressive);
        for (auto* t : { &out, &in }) {
            (*t)->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, color.full ? MFNominalRange_0_255 : MFNominalRange_16_235);
            (*t)->SetUINT32(MF_MT_YUV_MATRIX, color.matrix == 1 ? 1 : color.matrix == 9 ? 4 : 2);
        }
        out->SetUINT32(MF_MT_AVG_BITRATE, (UINT32)p.rate);
        out->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
        in->SetUINT32(MF_MT_DEFAULT_STRIDE, p.w);

        // measured against the other modes: this one gives the best picture and stays closest to the rate
        MFCreateAttributes(settings.out(), 6);
        settings->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR);
        settings->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, (UINT32)p.rate);
        settings->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, (UINT32)(p.rate * 2));
        settings->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 80);
        settings->SetUINT32(CODECAPI_AVEncMPVGOPSize, (UINT32)std::max(1., p.fps * 4));
        settings->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2);
        if (FAILED(w->AddStream(out.p, &video)) || FAILED(w->SetInputMediaType(video, in.p, settings.p))) return false;

        if (soundHz) {
            auto aac = audioType(MFAudioFormat_AAC, soundHz, 2), pcm = audioType(MFAudioFormat_PCM, soundHz, 2);
            aac->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, p.soundRate / 8);
            pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, soundHz * 4);
            pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
            if (FAILED(w->AddStream(aac.p, &sound)) || FAILED(w->SetInputMediaType(sound, pcm.p, 0))) { err = L"Windows' AAC encoder did not start."; return false; }
        }
        return SUCCEEDED(w->BeginWriting());
    }
    // fill(pointer) writes the picture or the sound. Times are in 100 ns
    template <class F> bool send(DWORD stream, size_t bytes, int64_t time, int64_t dur, F fill) {
        auto s = makeSample(bytes, time, dur, fill);
        return s && SUCCEEDED(w->WriteSample(stream, s.p));
    }
    bool finish() { return SUCCEEDED(w->Finalize()); }
};
