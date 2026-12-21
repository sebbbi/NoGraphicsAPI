#include <NoGraphicsAPI/NoGraphicsAPI.hpp>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{

constexpr int skipped = 77;
constexpr size_t batch_command_count = 40;
constexpr uint32 batch_submission_count = 4;
constexpr uint32 test_gpu_heap_size = 1024u * 1024u;

constexpr uint64 element_count(uint64 byte_count, uint64 element_size) noexcept
{
    return 1 + (byte_count - 1) / element_size;
}

bool valid_size_align(gpu::SizeAlign size_align, uint64 common_alignment) noexcept
{
    return size_align.size != 0 && size_align.align != 0 && (size_align.align & (size_align.align - 1)) == 0 &&
           common_alignment >= size_align.align && common_alignment % size_align.align == 0;
}

bool test_gpu_heaps(gpu::Device* device) noexcept
{
    constexpr uint64 sizes[]{1, 15, 16, 17, test_gpu_heap_size};
    constexpr size_t size_count = sizeof(sizes) / sizeof(sizes[0]);
    gpu::GpuHeap heaps[size_count]{};
    bool valid = true;
    for (size_t index = 0; index < size_count; ++index)
    {
        heaps[index] = gpu::create_gpu_heap(device, sizes[index]);
        const gpu::GpuRange range = gpu::gpu_range(heaps[index]);
        const gpu::GpuRange nested_range = gpu::gpu_range(heaps[index].range);
        valid = valid && heaps[index].range.cpu && heaps[index].range.gpu && heaps[index].range.size == sizes[index] && heaps[index].owner &&
                reinterpret_cast<uintptr>(heaps[index].range.cpu) % 16 == 0 &&
                reinterpret_cast<uintptr>(heaps[index].range.gpu) % 16 == 0 &&
                range.gpu == heaps[index].range.gpu && range.size == heaps[index].range.size &&
                nested_range.gpu == range.gpu && nested_range.size == range.size;
    }
    const gpu::GpuHeap readback = gpu::create_gpu_heap(device, 1, gpu::MemoryType::readback);
    const gpu::GpuHeap gpu_only = gpu::create_gpu_heap(device, 1, gpu::MemoryType::gpu_only);
    valid = valid && readback.range.cpu && readback.range.gpu && reinterpret_cast<uintptr>(readback.range.cpu) % 16 == 0 &&
            reinterpret_cast<uintptr>(readback.range.gpu) % 16 == 0 && readback.range.size == 1 && readback.owner &&
            !gpu_only.range.cpu && gpu_only.range.gpu && reinterpret_cast<uintptr>(gpu_only.range.gpu) % 16 == 0 &&
            gpu_only.range.size == 1 && gpu_only.owner;
    for (const gpu::GpuHeap& heap : heaps)
        gpu::destroy_gpu_heap(heap);
    gpu::destroy_gpu_heap(readback);
    gpu::destroy_gpu_heap(gpu_only);
    return valid;
}

bool test_descriptor_heaps(gpu::Device* device, gpu::TimelineSemaphore* timeline, uint64& next_timeline_value) noexcept
{
    gpu::TextureDescriptorHeap* texture_heap = gpu::create_texture_descriptor_heap(device, 2);
    gpu::SamplerDescriptorHeap* sampler_heap = gpu::create_sampler_descriptor_heap(device, 2);
    gpu::write_sampler_descriptor(sampler_heap, 0, {
                                      .min_filter = gpu::Filter::nearest,
                                      .mip_filter = gpu::Filter::nearest,
                                      .address_u = gpu::AddressMode::clamp_to_edge,
                                      .address_w = gpu::AddressMode::clamp_to_edge,
                                      .anisotropic = true,
                                      .compare_enabled = true,
                                      .compare = gpu::CompareOp::greater_equal,
                                  });

    gpu::CommandPool* pool = gpu::create_command_pool(device);
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    gpu::copy_sampler_descriptors(sampler_heap, 0, sampler_heap, 1, 1);
    gpu::set_texture_descriptor_heap(commands, texture_heap);
    gpu::set_sampler_descriptor_heap(commands, sampler_heap);
    gpu::set_viewport(commands, {.x = 1.0f, .y = 2.0f, .width = 3.0f, .height = 4.0f, .min_depth = 0.25f, .max_depth = 0.75f});
    gpu::set_scissor(commands, {.x = 5, .y = 6, .width = 7, .height = 8});
    gpu::set_depth_stencil(commands, {
        .depth_test = true,
        .depth_write = true,
        .depth_compare = gpu::CompareOp::greater_equal,
        .stencil_test = true,
        .stencil_read_mask = 0x7f,
        .stencil_write_mask = 0x3f,
        .front = {
            .compare = gpu::CompareOp::equal,
            .fail = gpu::StencilOp::replace,
            .pass = gpu::StencilOp::increment_wrap,
            .depth_fail = gpu::StencilOp::decrement_clamp,
            .reference = 11,
        },
        .back = {
            .compare = gpu::CompareOp::not_equal,
            .fail = gpu::StencilOp::zero,
            .pass = gpu::StencilOp::invert,
            .depth_fail = gpu::StencilOp::increment_clamp,
            .reference = 17,
        },
    });
    const gpu::TimelinePoint completion{
        .semaphore = timeline,
        .value = ++next_timeline_value,
    };
    gpu::end_commands(commands);
    gpu::submit(device, {.commands = {commands}, .completion = completion});
    gpu::wait_timeline(completion);
    gpu::destroy_command_pool(pool);
    gpu::destroy_texture_descriptor_heap(texture_heap);
    gpu::destroy_sampler_descriptor_heap(sampler_heap);
    return true;
}

bool test_batch_growth_and_reuse(gpu::Device* device, gpu::TimelineSemaphore* timeline, uint64& next_timeline_value) noexcept
{
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    gpu::CommandBuffer* high_water_commands[batch_command_count]{};
    bool valid = true;
    for (uint32 submission = 0; submission < batch_submission_count; ++submission)
    {
        gpu::CommandBuffer* commands[batch_command_count]{};
        for (size_t index = 0; index < batch_command_count; ++index)
        {
            commands[index] = gpu::begin_commands(pool);
            if (submission == 0)
                high_water_commands[index] = commands[index];
            else if (submission == 1)
                valid = valid && commands[index] == high_water_commands[index];
            gpu::end_commands(commands[index]);
        }

        const gpu::TimelinePoint completion{
            .semaphore = timeline,
            .value = ++next_timeline_value,
        };
        gpu::submit(device, {.commands = commands, .completion = completion});
        gpu::wait_timeline(completion);
        gpu::reset_command_pool(pool);
    }
    gpu::destroy_command_pool(pool);
    return valid;
}

bool test_timestamp_readback(gpu::Device* device, gpu::TimelineSemaphore* timeline, uint64& next_timeline_value) noexcept
{
    const bool enabled = gpu::get_device_caps(device).timestamp_period_ns != 0;
    constexpr uint32 context_count = 3;
    constexpr uint32 slot_words = 514;
    constexpr uint32 word_count = context_count * slot_words;
    constexpr uint32 counts[4][context_count]{{256, 4, 17}, {1, 0, 3}, {9, 256, 2}, {0, 2, 1}};
    constexpr uint64 sentinel = ~uint64{0};
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    uint64 cpu[word_count];
    uint64 second_cpu[4];
    uint64 discarded = sentinel;
    uint64 previous_batch_end = 0;
    bool valid = true;
    for (uint32 batch = 0; batch < 4; ++batch)
    {
        for (uint32 word = 0; word < word_count; ++word) cpu[word] = sentinel;
        gpu::CommandBuffer* unsubmitted = gpu::begin_commands(pool);
        gpu::write_timestamp(unsubmitted, &discarded);
        if (batch & 1u) gpu::end_commands(unsubmitted);
        gpu::CommandBuffer* submitted[context_count]{};
        const uint32 first = 1 + (batch & 1u);
        for (uint32 context = 0; context < context_count; ++context)
        {
            gpu::CommandBuffer* commands = gpu::begin_commands(pool);
            submitted[context_count - context - 1] = commands;
            const uint32 stride = 1 + ((batch + context) & 1u);
            for (uint32 index = 0; index < counts[batch][context]; ++index)
                gpu::write_timestamp(commands, cpu + context * slot_words + first + index * stride);
            gpu::end_commands(commands);
        }
        // All contexts remain recorded together, and execute in the opposite order. No caller query object or host barrier is needed.
        const gpu::TimelinePoint completion{.semaphore = timeline, .value = ++next_timeline_value};
        gpu::submit(device, {.commands = submitted, .completion = completion});
        gpu::wait_timeline(completion);
        bool batch_valid = discarded == sentinel;
        for (uint32 word = 0; word < word_count; ++word) batch_valid = cpu[word] == sentinel && batch_valid;
        gpu::read_timestamps(pool);
        batch_valid = discarded == sentinel && batch_valid;
        for (uint32 word = 0; word < word_count; ++word)
        {
            const uint32 context = word / slot_words;
            const uint32 offset = word % slot_words;
            const uint32 stride = 1 + ((batch + context) & 1u);
            const bool written = enabled && offset >= first && (offset - first) % stride == 0 && (offset - first) / stride < counts[batch][context];
            batch_valid = batch_valid && (written ? cpu[word] != sentinel : cpu[word] == sentinel);
        }
        uint64 first_tick = 0;
        uint64 previous_tick = 0;
        bool have_tick = false;
        for (uint32 order = 0; order < context_count; ++order)
        {
            const uint32 context = context_count - order - 1;
            const uint32 stride = 1 + ((batch + context) & 1u);
            for (uint32 index = 0; index < counts[batch][context]; ++index)
            {
                const uint64 tick = cpu[context * slot_words + first + index * stride];
                if (have_tick) batch_valid = batch_valid && tick >= previous_tick;
                else first_tick = tick;
                previous_tick = tick;
                have_tick = true;
            }
        }
        if (enabled) batch_valid = batch_valid && (batch == 0 || first_tick != previous_batch_end);
        previous_batch_end = previous_tick;
        if (!batch_valid) fprintf(stderr, "Timestamp readback failed in batch %u.\n", batch);
        valid = valid && batch_valid;
        for (uint32 word = 0; word < word_count; ++word) cpu[word] = sentinel;
        gpu::read_timestamps(pool);
        for (uint32 word = 0; word < word_count; ++word) valid = cpu[word] == sentinel && valid;
        gpu::reset_command_pool(pool);
    }
    for (uint32 word = 0; word < word_count; ++word) cpu[word] = sentinel;
    for (uint32 word = 0; word < 4; ++word) second_cpu[word] = sentinel;
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    gpu::write_timestamp(commands, cpu);
    gpu::write_timestamp(commands, second_cpu);
    gpu::write_timestamp(commands, cpu + 1);
    const gpu::TimelinePoint completion{.semaphore = timeline, .value = ++next_timeline_value};
    gpu::end_commands(commands);
    gpu::submit(device, {.commands = {commands}, .completion = completion});
    gpu::wait_timeline(completion);
    gpu::read_timestamps(pool);
    bool separate_destinations_valid = enabled
        ? cpu[0] != sentinel && second_cpu[0] != sentinel && cpu[1] != sentinel && cpu[0] <= second_cpu[0] && second_cpu[0] <= cpu[1]
        : cpu[0] == sentinel && second_cpu[0] == sentinel && cpu[1] == sentinel;
    for (uint32 word = 2; word < word_count; ++word) separate_destinations_valid = separate_destinations_valid && cpu[word] == sentinel;
    for (uint32 word = 1; word < 4; ++word) separate_destinations_valid = separate_destinations_valid && second_cpu[word] == sentinel;
    if (!separate_destinations_valid) fprintf(stderr, "Timestamp readback failed across separate CPU arrays.\n");
    valid = valid && separate_destinations_valid;
    gpu::reset_command_pool(pool);
    commands = gpu::begin_commands(pool);
    gpu::write_timestamp(commands, &discarded);
    gpu::end_commands(commands);
    const gpu::TimelinePoint unread_completion{.semaphore = timeline, .value = ++next_timeline_value};
    gpu::submit(device, {.commands = {commands}, .completion = unread_completion});
    gpu::wait_timeline(unread_completion);
    gpu::reset_command_pool(pool);
    gpu::read_timestamps(pool);
    valid = discarded == sentinel && valid;
    gpu::destroy_command_pool(pool);
    return valid;
}

bool test_timestamp_capacity(uint32 count) noexcept
{
    const gpu::DeviceInit initialized = gpu::create_device({.timestamp_query_count = count, .allow_descriptor_buffer_fallback = true});
    if (initialized.error != gpu::Error::none) return false;
    gpu::Device* device = initialized.device;
    const bool enabled = gpu::get_device_caps(device).timestamp_period_ns != 0;
    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    uint64* cpu = static_cast<uint64*>(malloc(sizeof(uint64) * (count + 2)));
    constexpr uint64 sentinel = ~uint64{0};
    uint64 previous_result = 0;
    bool valid = true;
    for (uint32 batch = 0; batch < 4; ++batch)
    {
        for (uint32 index = 0; index < count + 2; ++index) cpu[index] = sentinel;
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        for (uint32 index = 0; index < count; ++index) gpu::write_timestamp(commands, cpu + index + 1);
        const gpu::TimelinePoint completion{.semaphore = timeline, .value = batch + 1};
        gpu::end_commands(commands);
        gpu::submit(device, {.commands = {commands}, .completion = completion});
        gpu::wait_timeline(completion);
        gpu::read_timestamps(pool);
        gpu::reset_command_pool(pool);
        bool batch_valid = cpu[0] == sentinel && cpu[count + 1] == sentinel && (!enabled || batch == 0 || cpu[1] != previous_result);
        for (uint32 index = 1; index <= count; ++index)
            batch_valid = batch_valid && (enabled ? cpu[index] != sentinel && (index == 1 || cpu[index] >= cpu[index - 1]) : cpu[index] == sentinel);
        previous_result = cpu[1];
        if (!batch_valid) fprintf(stderr, "Timestamp capacity %u failed in batch %u.\n", count, batch);
        valid = valid && batch_valid;
        gpu::wait_idle(device);
    }
    gpu::destroy_command_pool(pool);
    free(cpu);
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    return valid;
}

bool test_without_timestamps(uint32 query_count = 0) noexcept
{
    const gpu::DeviceInit initialized = gpu::create_device({.timestamp_query_count = query_count, .allow_descriptor_buffer_fallback = true});
    if (initialized.error != gpu::Error::none) return false;
    gpu::Device* device = initialized.device;
    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    const gpu::GpuHeap source = gpu::create_gpu_heap(device, sizeof(uint64) * batch_command_count);
    const gpu::GpuHeap readback = gpu::create_gpu_heap(device, sizeof(uint64) * (batch_command_count * 2 + 1), gpu::MemoryType::readback);
    uint64* source_cpu = reinterpret_cast<uint64*>(source.range.cpu);
    uint64* readback_cpu = reinterpret_cast<uint64*>(readback.range.cpu);
    gpu::CommandBuffer* first_commands[batch_command_count]{};
    constexpr uint64 sentinel = ~uint64{0};
    bool valid = true;
    for (uint32 batch = 0; batch < batch_submission_count; ++batch)
    {
        for (size_t index = 0; index < batch_command_count; ++index) source_cpu[index] = uint64(batch + 1) * 1000 + index;
        for (size_t index = 0; index < batch_command_count * 2 + 1; ++index) readback_cpu[index] = sentinel;
        gpu::CommandBuffer* commands[batch_command_count]{};
        bool batch_valid = true;
        for (size_t index = 0; index < batch_command_count; ++index)
        {
            commands[index] = gpu::begin_commands(pool);
            if (batch == 0) first_commands[index] = commands[index];
            else batch_valid = batch_valid && commands[index] == first_commands[index];
            gpu::write_timestamp(commands[index], readback_cpu + index * 2);
            gpu::copy_memory(commands[index], {.gpu = source.range.gpu + index * sizeof(uint64), .size = sizeof(uint64)},
                             {.gpu = readback.range.gpu + (index * 2 + 1) * sizeof(uint64), .size = sizeof(uint64)});
            gpu::write_timestamp(commands[index], readback_cpu + index * 2 + 2);
            gpu::barrier(commands[index], gpu::Stage::transfer, gpu::Access::transfer_write, gpu::Stage::host, gpu::Access::host_read);
            gpu::end_commands(commands[index]);
        }
        const gpu::TimelinePoint completion{.semaphore = timeline, .value = batch + 1};
        gpu::submit(device, {.commands = commands, .completion = completion});
        gpu::wait_timeline(completion);
        gpu::read_timestamps(pool);
        gpu::reset_command_pool(pool);
        for (size_t index = 0; index < batch_command_count; ++index)
            batch_valid = batch_valid && readback_cpu[index * 2] == sentinel && readback_cpu[index * 2 + 1] == uint64(batch + 1) * 1000 + index;
        batch_valid = batch_valid && readback_cpu[batch_command_count * 2] == sentinel;
        if (!batch_valid) fprintf(stderr, "Command readback with timestamps disabled failed in batch %u.\n", batch);
        valid = valid && batch_valid;
        gpu::wait_idle(device);
    }
    gpu::destroy_command_pool(pool);
    gpu::destroy_gpu_heap(readback);
    gpu::destroy_gpu_heap(source);
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    return valid;
}

gpu::Format combined_depth_stencil_format(gpu::Device* device) noexcept
{
    constexpr gpu::TextureUsage usage =
        gpu::TextureUsage::depth_stencil_attachment;
    if (gpu::supports_texture_format(
            device, gpu::Format::d24_unorm_s8_uint, usage))
    {
        return gpu::Format::d24_unorm_s8_uint;
    }
    if (gpu::supports_texture_format(
            device, gpu::Format::d32_float_s8_uint, usage))
    {
        return gpu::Format::d32_float_s8_uint;
    }
    return gpu::Format::undefined;
}

void record_attachment_subresource_passes(gpu::CommandBuffer* commands, gpu::RenderView* color_view, gpu::RenderView* depth_stencil_view) noexcept
{
    if (color_view)
    {
        const gpu::ColorAttachment attachment{
            .render_view = color_view,
            .load = gpu::LoadOp::clear,
            .clear = {.x = 0.1f, .y = 0.2f, .z = 0.3f, .w = 1.0f},
        };
        gpu::begin_render_pass(commands, {.colors = {&attachment, 1}});
        gpu::end_render_pass(commands);
    }
    if (depth_stencil_view)
    {
        const gpu::RenderingDesc rendering{
            .depth = {
                .render_view = depth_stencil_view,
                .load = gpu::LoadOp::clear,
                .clear = 0.5f,
            },
            .stencil = {
                .render_view = depth_stencil_view,
                .load = gpu::LoadOp::clear,
                .clear = 7,
            },
        };
        gpu::begin_render_pass(commands, rendering);
        gpu::end_render_pass(commands);
    }
}

bool test_placed_textures(gpu::Device* device, const gpu::DeviceCaps& caps, gpu::TimelineSemaphore* timeline, uint64& next_timeline_value) noexcept
{
    const uint64 texture_heap_alignment = caps.texture_heap_alignment;
    constexpr gpu::TextureDesc first_desc{
        .extent = {.x = 17, .y = 9, .z = 1},
        .usage = gpu::TextureUsage::sampled,
    };
    constexpr gpu::TextureDesc second_desc{
        .extent = {.x = 31, .y = 15, .z = 1},
        .mip_levels = 3,
        .usage = gpu::TextureUsage::sampled,
    };
    const gpu::SizeAlign first_size_align = gpu::get_texture_size_align(device, first_desc);
    const gpu::SizeAlign second_size_align = gpu::get_texture_size_align(device, second_desc);
    if (!valid_size_align(first_size_align, texture_heap_alignment) || !valid_size_align(second_size_align, texture_heap_alignment))
        return false;

    uint64 heap_elements = element_count(first_size_align.size, texture_heap_alignment);
    const uint64 second_offset = heap_elements * texture_heap_alignment;
    heap_elements += element_count(second_size_align.size, texture_heap_alignment);

    constexpr gpu::TextureUsage broad_usage =
        gpu::TextureUsage::sampled | gpu::TextureUsage::storage | gpu::TextureUsage::transfer_destination;
    const bool has_broad_3d = gpu::supports_texture_format(device, gpu::Format::rgba32_float, broad_usage);
    constexpr gpu::TextureDesc broad_3d_desc{
        .type = gpu::TextureType::three_d,
        .extent = {.x = 16, .y = 8, .z = 4},
        .mip_levels = 4,
        .format = gpu::Format::rgba32_float,
        .usage = broad_usage,
    };
    gpu::SizeAlign broad_3d_size_align{};
    uint64 broad_3d_offset = 0;
    if (has_broad_3d)
    {
        broad_3d_size_align = gpu::get_texture_size_align(device, broad_3d_desc);
        if (!valid_size_align(broad_3d_size_align, texture_heap_alignment))
            return false;
        broad_3d_offset = heap_elements * texture_heap_alignment;
        heap_elements += element_count(broad_3d_size_align.size, texture_heap_alignment);
    }

    constexpr gpu::TextureDesc mutable_desc{
        .extent = {.x = 19, .y = 11, .z = 1},
        .mip_levels = 3,
        .mutable_format = true,
        .usage = gpu::TextureUsage::sampled,
    };
    const gpu::SizeAlign mutable_size_align = gpu::get_texture_size_align(device, mutable_desc);
    if (!valid_size_align(mutable_size_align, texture_heap_alignment))
        return false;
    const uint64 mutable_offset = heap_elements * texture_heap_alignment;
    heap_elements += element_count(mutable_size_align.size, texture_heap_alignment);

    gpu::Format compressed_format = gpu::Format::undefined;
    if (caps.texture_compression_bc && gpu::supports_texture_format(device, gpu::Format::bc7_unorm, gpu::TextureUsage::sampled))
        compressed_format = gpu::Format::bc7_unorm;
    else if (caps.texture_compression_astc && gpu::supports_texture_format(device, gpu::Format::astc_4x4_unorm, gpu::TextureUsage::sampled))
        compressed_format = gpu::Format::astc_4x4_unorm;
    const bool has_compressed = compressed_format != gpu::Format::undefined;
    const gpu::TextureDesc compressed_desc{
        .extent = {.x = 20, .y = 12, .z = 1},
        .mip_levels = 4,
        .format = compressed_format,
        .usage = gpu::TextureUsage::sampled,
    };
    gpu::SizeAlign compressed_size_align{};
    uint64 compressed_offset = 0;
    if (has_compressed)
    {
        compressed_size_align = gpu::get_texture_size_align(device, compressed_desc);
        if (!valid_size_align(compressed_size_align, texture_heap_alignment))
            return false;
        compressed_offset = heap_elements * texture_heap_alignment;
        heap_elements += element_count(compressed_size_align.size, texture_heap_alignment);
    }

    constexpr gpu::TextureUsage color_usage = gpu::TextureUsage::color_attachment;
    const bool has_color = gpu::supports_texture_format(device, gpu::Format::rgba8_unorm, color_usage);
    constexpr gpu::TextureDesc color_desc{
        .type = gpu::TextureType::cube,
        .extent = {.x = 8, .y = 8, .z = 1},
        .mip_levels = 3,
        .layer_count = 6,
        .usage = color_usage,
    };
    gpu::SizeAlign color_size_align{};
    uint64 color_offset = 0;
    if (has_color)
    {
        color_size_align = gpu::get_texture_size_align(device, color_desc);
        if (!valid_size_align(color_size_align, texture_heap_alignment))
            return false;
        color_offset = heap_elements * texture_heap_alignment;
        heap_elements += element_count(color_size_align.size, texture_heap_alignment);
    }

    const gpu::Format depth_stencil_format = combined_depth_stencil_format(device);
    const bool has_depth_stencil = depth_stencil_format != gpu::Format::undefined;
    constexpr gpu::TextureUsage sampled_depth_stencil_usage =
        gpu::TextureUsage::sampled | gpu::TextureUsage::depth_stencil_attachment;
    const bool sampled_depth_stencil = has_depth_stencil && gpu::supports_texture_format(device, depth_stencil_format, sampled_depth_stencil_usage);
    const gpu::TextureDesc depth_stencil_desc{
        .type = gpu::TextureType::two_d_array,
        .extent = {.x = 8, .y = 8, .z = 1},
        .mip_levels = 3,
        .layer_count = 2,
        .format = depth_stencil_format,
        .usage = sampled_depth_stencil ? sampled_depth_stencil_usage : gpu::TextureUsage::depth_stencil_attachment,
    };
    gpu::SizeAlign depth_stencil_size_align{};
    uint64 depth_stencil_offset = 0;
    if (has_depth_stencil)
    {
        depth_stencil_size_align = gpu::get_texture_size_align(device, depth_stencil_desc);
        if (!valid_size_align(depth_stencil_size_align, texture_heap_alignment))
            return false;
        depth_stencil_offset = heap_elements * texture_heap_alignment;
        heap_elements += element_count(depth_stencil_size_align.size, texture_heap_alignment);
    }

    const uint64 heap_size = heap_elements * texture_heap_alignment;
    gpu::TextureHeap texture_heap = gpu::create_texture_heap(device, heap_size);
    gpu::Texture* first = gpu::create_texture(device, first_desc, texture_heap, 0);
    gpu::Texture* second = gpu::create_texture(device, second_desc, texture_heap, second_offset);
    gpu::Texture* broad_3d = has_broad_3d ? gpu::create_texture(device, broad_3d_desc, texture_heap, broad_3d_offset) : nullptr;
    gpu::Texture* mutable_texture = gpu::create_texture(device, mutable_desc, texture_heap, mutable_offset);
    gpu::Texture* compressed = has_compressed ? gpu::create_texture(device, compressed_desc, texture_heap, compressed_offset) : nullptr;
    gpu::Texture* color = has_color ? gpu::create_texture(device, color_desc, texture_heap, color_offset) : nullptr;
    gpu::Texture* depth_stencil =
        has_depth_stencil ? gpu::create_texture(device, depth_stencil_desc, texture_heap, depth_stencil_offset) : nullptr;
    gpu::CommandPool* pool = gpu::create_command_pool(device);
    gpu::CommandBuffer* commands = gpu::begin_commands(pool);
    gpu::initialize_texture(commands, first);
    gpu::initialize_texture(commands, second);
    gpu::initialize_texture(commands, mutable_texture);
    if (broad_3d) gpu::initialize_texture(commands, broad_3d);
    if (compressed) gpu::initialize_texture(commands, compressed);
    if (color) gpu::initialize_texture(commands, color);
    if (depth_stencil) gpu::initialize_texture(commands, depth_stencil);
#if defined(NDEBUG)
    if (sampled_depth_stencil)
    {
        gpu::TextureDescriptorHeap* descriptor_heap =
            gpu::create_texture_descriptor_heap(device, 1);
        gpu::write_texture_descriptor(descriptor_heap, 0, depth_stencil, gpu::TextureDescriptorType::sampled);
        gpu::write_texture_descriptor(descriptor_heap, 0, depth_stencil, gpu::TextureDescriptorType::sampled, {.aspect = gpu::TextureAspect::stencil});
        gpu::destroy_texture_descriptor_heap(descriptor_heap);
    }
#endif
    gpu::TextureHeap recording_heap = gpu::create_texture_heap(device, first_size_align.size);
    gpu::RenderView* color_render_view = color ? gpu::create_render_view(color, {.mip_level = 2, .slice = 5}) : nullptr;
    gpu::RenderView* depth_stencil_render_view =
        depth_stencil ? gpu::create_render_view(depth_stencil, {.mip_level = 1, .slice = 1}) : nullptr;
    record_attachment_subresource_passes(commands, color_render_view, depth_stencil_render_view);
    const gpu::TimelinePoint completion{
        .semaphore = timeline,
        .value = ++next_timeline_value,
    };
    gpu::end_commands(commands);
    gpu::submit(device, {.commands = {commands}, .completion = completion});
    gpu::wait_timeline(completion);
    gpu::destroy_command_pool(pool);
    gpu::destroy_render_view(depth_stencil_render_view);
    gpu::destroy_render_view(color_render_view);
    gpu::destroy_texture(depth_stencil);
    gpu::destroy_texture(color);
    gpu::destroy_texture(compressed);
    gpu::destroy_texture(mutable_texture);
    gpu::destroy_texture(broad_3d);
    gpu::destroy_texture(second);
    gpu::destroy_texture(first);
    gpu::destroy_texture_heap(recording_heap);
    gpu::destroy_texture_heap(texture_heap);
    return true;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc == 2 && strcmp(argv[1], "--timestamps-unavailable") == 0)
        return test_without_timestamps(256) ? 0 : 1;

    const gpu::DeviceInit device_init = gpu::create_device({.allow_descriptor_buffer_fallback = true});
    if (device_init.error == gpu::Error::unsupported)
        return skipped;
    if (device_init.error != gpu::Error::none)
        return 1;

    gpu::Device* device = device_init.device;
    const gpu::DeviceCaps& caps = gpu::get_device_caps(device);
    gpu::TimelineSemaphore* timeline = gpu::create_timeline_semaphore(device);
    uint64 next_timeline_value = 0;
    const bool valid = caps.texture_heap_alignment != 0 &&
                       (caps.texture_heap_alignment & (caps.texture_heap_alignment - 1)) == 0 &&
                       test_gpu_heaps(device) &&
                       test_descriptor_heaps(device, timeline, next_timeline_value) &&
                       test_placed_textures(device, caps, timeline, next_timeline_value) &&
                       test_timestamp_readback(device, timeline, next_timeline_value) &&
                       test_batch_growth_and_reuse(device, timeline, next_timeline_value);
    gpu::wait_idle(device);
    gpu::destroy_timeline_semaphore(timeline);
    gpu::destroy_device(device);
    return valid && test_timestamp_capacity(1) && test_timestamp_capacity(513) && test_timestamp_capacity(4097) && test_without_timestamps() ? 0 : 1;
}
