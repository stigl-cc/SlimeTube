#pragma once
#include <memory>
#include <functional>
#include <stdexcept>

extern "C" {
#include <libswscale/swscale.h>
#include <libavutil/frame.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/rational.h>
#include <libswresample/swresample.h>
#include <libavcodec/codec_par.h>
#include <libavfilter/avfilter.h>
}

namespace SlimyTube {
    class video_proc_error : public std::runtime_error {
        public:
        bool isUserCaused;
        video_proc_error(bool isUserCaused, const char* const message) throw();
    };

    struct ResampleContextDeleter { void operator()(SwrContext*) const; };
    typedef std::unique_ptr<SwrContext, ResampleContextDeleter> resample_cxt_ptr_t;

    struct ResampleOutputDeleter { void operator()(uint8_t*) const; };
    typedef std::unique_ptr<uint8_t, ResampleOutputDeleter> resample_out_ptr_t;

    struct FilterGraphDeleter { void operator()(AVFilterGraph*) const; };
    typedef std::unique_ptr<AVFilterGraph, FilterGraphDeleter> filter_graph_ptr_t;

    struct FilterContextDeleter { void operator()(AVFilterContext*) const; };
    typedef std::unique_ptr<AVFilterContext, FilterContextDeleter> filter_cxt_ptr_t;

    struct ResizeContextDeleter { void operator()(SwsContext*) const; };
    typedef std::unique_ptr<SwsContext, ResizeContextDeleter> resize_cxt_ptr_t;

    struct CodecContextDeleter { void operator()(AVCodecContext*) const; };
    typedef std::unique_ptr<AVCodecContext, CodecContextDeleter> codec_cxt_ptr_t;

    struct FormatContextDeleter { void operator()(AVFormatContext*) const; };
    typedef std::unique_ptr<AVFormatContext, FormatContextDeleter> format_cxt_ptr_t;

    struct PacketDeleter {void operator()(AVPacket*) const; };
    typedef std::unique_ptr<AVPacket, PacketDeleter> packet_ptr_t;

    struct StreamDeleter { void operator()(const AVStream*) const; };
    typedef std::unique_ptr<AVStream, StreamDeleter> stream_ptr_t;

    struct FrameDeleter { void operator()(AVFrame*) const; };
    typedef std::unique_ptr<AVFrame, FrameDeleter> unique_frame_ptr_t;
    typedef std::shared_ptr<AVFrame> frame_ptr_t;
    typedef std::weak_ptr<AVFrame> weak_frame_ptr_t;

    typedef std::function<void(weak_frame_ptr_t frame)> video_callback_t;
    typedef std::function<void(weak_frame_ptr_t frame)> audio_callback_t;

    enum struct VideoRotation {
        r0,
        r90,
        r180,
        r270,
    };

    typedef int dimension_t;
    struct resolution_t { dimension_t w, h; };

    struct VideoTarget {
        int
            width,
            height;
        int v_bitrate;
        int a_bitrate;
        int a_samprate;
        AVCodecID
            videoCodec = AV_CODEC_ID_H264,
            audioCodec = AV_CODEC_ID_AAC;
    };

    class SupportedTarget {
        public:
        int ratio_num, ratio_den;
        int width, height;
        int max_bitrate;
        std::vector<size_t> also_encode;
    };
}
