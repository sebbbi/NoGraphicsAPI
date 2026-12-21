#include "root_storage16_shared.h"
#include "shader_code.h"
#include <stddef.h>
#include <string.h>

using namespace gpu;

static_assert(sizeof(RootStorage16) == 16 && offsetof(RootStorage16, a) == 8 && offsetof(RootStorage16, b) == 10);

int main()
{
    const DeviceInit init = create_device({.allow_descriptor_buffer_fallback = true});
    if (init.error != Error::none) return init.error == Error::unsupported ? 77 : 1;
    Device* device = init.device;
    if (!get_device_caps(device).storage_root16)
    {
        destroy_device(device);
        return 77;
    }

    const Span<byte> code = read_shader(NOGRAPHICSAPI_ROOT_STORAGE16_PATH);
    PSO* pso = code.data ? create_compute_pso(device, {.code = {code.data, code.size}, .entry_point = "computeMain"}) : nullptr;
    free(code.data);
    if (!pso) { destroy_device(device); return 1; }
    const GpuHeap upload = create_gpu_heap(device, sizeof(RootStorage16));
    const GpuHeap readback = create_gpu_heap(device, sizeof(float), MemoryType::readback);
    CommandPool* pool = create_command_pool(device);
    const TimelinePoint done{.semaphore = create_timeline_semaphore(device), .value = 1};
    CommandBuffer* commands = upload.owner && readback.owner && pool && done.semaphore ? begin_commands(pool) : nullptr;
    bool valid = false;
    if (commands)
    {
        // Binary16 encodings for 1.5 and -0.25.
        const RootStorage16 root{.output = reinterpret_cast<float*>(readback.range.gpu), .a = {.bits = 0x3e00}, .b = {.bits = 0xb400}};
        memcpy(upload.range.cpu, &root, sizeof(root));
        bind_pso(commands, pso);
        dispatch(commands, upload.range.gpu, {.x = 1, .y = 1, .z = 1});
        barrier(commands, Stage::compute, Access::shader_write, Stage::host, Access::host_read);
        end_commands(commands);
        submit(device, {.commands = {commands}, .completion = done});
        wait_timeline(done);
        float result;
        memcpy(&result, readback.range.cpu, sizeof(result));
        valid = result == 1.75f;
    }
    wait_idle(device);
    destroy_command_pool(pool);
    destroy_timeline_semaphore(done.semaphore);
    destroy_gpu_heap(readback);
    destroy_gpu_heap(upload);
    destroy_pso(pso);
    destroy_device(device);
    return valid ? 0 : 1;
}
