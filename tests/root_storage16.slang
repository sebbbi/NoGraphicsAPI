#include <NoGraphicsAPI/shader.slang>
#include "root_storage16_shared.h"

GPU_ROOT(RootStorage16, root);

[numthreads(1, 1, 1)]
void computeMain()
{
    *root.output = float(root.a) - float(root.b);
}
