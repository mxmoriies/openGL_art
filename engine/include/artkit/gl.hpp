#pragma once

#include <glad/gl.h>

namespace artkit {

const char* glErrorName(GLenum error);
void glCheck(const char* where);
void installGLDebugCallback();

} // namespace artkit
