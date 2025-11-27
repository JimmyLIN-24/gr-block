/* -*- c++ -*- */
#include "triggered_file_source_impl.h"
#include <gnuradio/io_signature.h>
#include <gnuradio/thread/thread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <boost/format.hpp>
#include <cstdio>
#include <stdexcept>
#include <boost/bind/bind.hpp> // 引入 boost bind

#ifdef _MSC_VER
#define GR_FSEEK _fseeki64
#define GR_FTELL _ftelli64
#define GR_FSTAT _fstati64
#define GR_FILENO _fileno
#define GR_STAT _stati64
#define S_ISREG(m) (((m)&S_IFMT) == S_IFREG)
#else
#define GR_FSEEK fseeko
#define GR_FTELL ftello
#define GR_FSTAT fstat
#define GR_FILENO fileno
#define GR_STAT stat
#endif

namespace gr {
namespace battack {

    triggered_file_source::sptr triggered_file_source::make(size_t itemsize,
                                                            const char* filename,
                                                            bool repeat,
                                                            bool use_trigger,
                                                            float threshold,
                                                            uint64_t start_offset_items,
                                                            uint64_t length_items)
    {
        return gnuradio::make_block_sptr<triggered_file_source_impl>(
            itemsize, filename, repeat, use_trigger, threshold, start_offset_items, length_items);
    }

    triggered_file_source_impl::triggered_file_source_impl(size_t itemsize,
                                                           const char* filename,
                                                           bool repeat,
                                                           bool use_trigger,
                                                           float threshold,
                                                           uint64_t start_offset_items,
                                                           uint64_t length_items)
        : sync_block("triggered_file_source",
                     io_signature::make(1, 1, sizeof(float)),
                     io_signature::make(1, 1, itemsize)),
          d_itemsize(itemsize),
          d_repeat(repeat),
          d_use_trigger(use_trigger),
          d_threshold(threshold),
          d_start_offset_items(start_offset_items),
          d_length_items(length_items),
          d_items_remaining(length_items),
          d_fp(0),
          d_new_fp(0),
          d_playing(false),
          d_has_triggered(false),
          d_updated(false),
          d_last_trigger_val(0.0f) // 默认初始电平为0
    {
        // 注册消息端口
        message_port_register_in(pmt::mp("trigger_msg"));
        // 使用 boost::placeholders::_1 显式指明占位符
        set_msg_handler(pmt::mp("trigger_msg"),
            boost::bind(&triggered_file_source_impl::handle_trigger_msg, this, boost::placeholders::_1));

        open(filename, start_offset_items, length_items);
        do_update();
        
        // 如果不使用触发，默认已触发，直接开始播放
        if (!d_use_trigger) {
            d_has_triggered = true;
            d_playing = true;
        }
    }

    triggered_file_source_impl::~triggered_file_source_impl()
    {
        if (d_fp) fclose(d_fp);
        if (d_new_fp) fclose(d_new_fp);
    }

    void triggered_file_source_impl::open(const char* filename,
                                          uint64_t start_offset_items,
                                          uint64_t length_items)
    {
        gr::thread::scoped_lock lock(fp_mutex);

        if (d_new_fp) {
            fclose(d_new_fp);
            d_new_fp = 0;
        }

        if ((d_new_fp = fopen(filename, "rb")) == NULL) {
            throw std::runtime_error("can't open file");
        }

        struct GR_STAT st;
        if (GR_FSTAT(GR_FILENO(d_new_fp), &st)) {
            fclose(d_new_fp);
            throw std::runtime_error("can't fstat file");
        }
        
        d_seekable = S_ISREG(st.st_mode);

        if (d_seekable) {
            if (GR_FSEEK(d_new_fp, start_offset_items * d_itemsize, SEEK_SET) == -1) {
                 fclose(d_new_fp);
                 throw std::runtime_error("can't fseek to offset");
            }
        }
        
        d_updated = true;
        d_start_offset_items = start_offset_items;
        d_length_items = length_items;
        d_items_remaining = length_items;
    }

    void triggered_file_source_impl::close()
    {
        gr::thread::scoped_lock lock(fp_mutex);
        if (d_new_fp) {
            fclose(d_new_fp);
            d_new_fp = NULL;
        }
        d_updated = true;
    }

    void triggered_file_source_impl::do_update()
    {
        if (d_updated) {
            gr::thread::scoped_lock lock(fp_mutex);
            if (d_fp) fclose(d_fp);
            d_fp = d_new_fp;
            d_new_fp = 0;
            d_updated = false;
            
            // 文件更新时，状态重置逻辑
            if (!d_use_trigger) {
                d_playing = true;
                d_has_triggered = true;
            } else {
                d_playing = false;
                d_has_triggered = false;
                d_last_trigger_val = 0.0f; // 重置触发状态
            }
        }
    }

    void triggered_file_source_impl::handle_trigger_msg(pmt::pmt_t msg)
    {
        gr::thread::scoped_lock lock(fp_mutex);
        
        // 只有在启用触发且未触发时才响应
        if (d_use_trigger && !d_has_triggered) {
            d_has_triggered = true;
            d_playing = true;
            
            if (d_seekable) {
                GR_FSEEK(d_fp, d_start_offset_items * d_itemsize, SEEK_SET);
                d_items_remaining = d_length_items;
            }
        }
    }

    int triggered_file_source_impl::read_chunk(char* out_buffer, int max_items)
    {
        int items_processed = 0;
        
        while (items_processed < max_items) {
            if (!d_playing) {
                memset(out_buffer, 0, (max_items - items_processed) * d_itemsize);
                return max_items;
            }

            int items_to_read = max_items - items_processed;
            if (d_length_items > 0 && d_items_remaining < (uint64_t)items_to_read) {
                items_to_read = (int)d_items_remaining;
            }

            size_t nread = fread(out_buffer, d_itemsize, items_to_read, d_fp);
            
            if (nread > 0) {
                items_processed += nread;
                out_buffer += nread * d_itemsize;
                if (d_length_items > 0) {
                    d_items_remaining -= nread;
                }
            }

            if ((int)nread < items_to_read) {
                if (d_repeat && d_seekable) {
                    if (GR_FSEEK(d_fp, d_start_offset_items * d_itemsize, SEEK_SET) == -1) {
                        d_playing = false;
                    } else {
                        d_items_remaining = d_length_items;
                    }
                } else {
                    d_playing = false;
                    memset(out_buffer, 0, (max_items - items_processed) * d_itemsize);
                    return max_items;
                }
            } else if (d_length_items > 0 && d_items_remaining == 0) {
                if (d_repeat && d_seekable) {
                     if (GR_FSEEK(d_fp, d_start_offset_items * d_itemsize, SEEK_SET) != -1) {
                        d_items_remaining = d_length_items;
                     } else {
                         d_playing = false;
                     }
                } else {
                    d_playing = false;
                }
            }
        }
        return items_processed;
    }

    int triggered_file_source_impl::work(int noutput_items,
                                         gr_vector_const_void_star& input_items,
                                         gr_vector_void_star& output_items)
    {
        const float* in_trigger = (const float*)input_items[0];
        char* out_data = (char*)output_items[0];

        do_update();
        
        if (!d_fp) {
            memset(out_data, 0, noutput_items * d_itemsize);
            return noutput_items;
        }

        gr::thread::scoped_lock lock(fp_mutex);

        int i = 0;
        while (i < noutput_items) {
            // 状态 1: 等待触发 (启用触发 且 还未触发过)
            if (d_use_trigger && !d_has_triggered) {
                bool triggered_now = false;
                
                // 逐点扫描上升沿
                for (; i < noutput_items; i++) {
                    float current_val = in_trigger[i];
                    
                    // 上升沿检测: 之前 <= 阈值，现在 > 阈值
                    if ((current_val > d_threshold) && (d_last_trigger_val <= d_threshold)) {
                        triggered_now = true;
                        d_has_triggered = true;
                        d_playing = true;
                        
                        if (d_seekable) {
                            GR_FSEEK(d_fp, d_start_offset_items * d_itemsize, SEEK_SET);
                            d_items_remaining = d_length_items;
                        }
                        
                        // 更新历史值
                        d_last_trigger_val = current_val;
                        break; 
                    }
                    
                    // 更新历史值
                    d_last_trigger_val = current_val;
                    
                    // 未触发，输出 0
                    memset(out_data, 0, d_itemsize);
                    out_data += d_itemsize;
                }
                
                if (!triggered_now) return noutput_items;
            }

            // 状态 2: 正在播放 (或刚刚触发)
            int items_left = noutput_items - i;
            if (items_left > 0) {
                read_chunk(out_data, items_left);
                return noutput_items;
            }
        }

        return noutput_items;
    }

} // namespace battack
} // namespace gr
