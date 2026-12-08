#include "artkit/shader.hpp"

#include "artkit/log.hpp"

#include <fstream>
#include <sstream>

namespace artkit {

namespace {

std::string readTextFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return {};
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

std::string trimLeft(const std::string& value) {
    const auto start = value.find_first_not_of(" \t");
    return start == std::string::npos ? std::string() : value.substr(start);
}

// Resolves `#include "relative/path.glsl"` recursively, relative to the includer.
std::string resolveIncludes(const std::filesystem::path& path, int depth, std::string& error) {
    if (depth > 12) {
        error = "include depth exceeded for " + path.string();
        return {};
    }

    const std::string source = readTextFile(path);
    if (source.empty()) {
        error = "cannot read shader file: " + path.string();
        return {};
    }

    std::istringstream input(source);
    std::ostringstream output;
    std::string line;

    while (std::getline(input, line)) {
        const std::string trimmed = trimLeft(line);
        if (trimmed.rfind("#include", 0) == 0) {
            const auto firstQuote = trimmed.find('"');
            const auto lastQuote = trimmed.rfind('"');
            if (firstQuote != std::string::npos && lastQuote != std::string::npos && lastQuote > firstQuote) {
                const std::string includeName = trimmed.substr(firstQuote + 1, lastQuote - firstQuote - 1);
                const std::filesystem::path includePath = path.parent_path() / includeName;
                output << resolveIncludes(includePath, depth + 1, error) << '\n';
                continue;
            }
        }
        output << line << '\n';
    }

    return output.str();
}

GLuint compileShader(GLenum type, const std::string& source, const std::string& label, std::string& error) {
    const GLuint shader = glCreateShader(type);
    const char* sourcePtr = source.c_str();
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        error += label + " compilation failed:\n" + log + "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

} // namespace

Shader::~Shader() {
    destroy();
}

void Shader::destroy() {
    if (m_program != 0) {
        glDeleteProgram(m_program);
        m_program = 0;
    }
    m_locations.clear();
}

bool Shader::loadFiles(const std::string& vertexPath,
                       const std::string& fragmentPath,
                       const std::string& name) {
    m_vertexPath = vertexPath;
    m_fragmentPath = fragmentPath;
    m_name = name.empty() ? std::filesystem::path(vertexPath).filename().string() : name;

    std::error_code ec;
    m_vertexWrite = std::filesystem::last_write_time(vertexPath, ec);
    m_fragmentWrite = std::filesystem::last_write_time(fragmentPath, ec);

    std::string includeError;
    const std::string vertexSource = resolveIncludes(vertexPath, 0, includeError);
    const std::string fragmentSource = resolveIncludes(fragmentPath, 0, includeError);
    if (!includeError.empty()) {
        m_error = includeError;
        logError(m_name + ": " + m_error);
        return false;
    }

    return build(vertexSource, fragmentSource, m_name);
}

bool Shader::loadSource(const std::string& vertexSource,
                        const std::string& fragmentSource,
                        const std::string& name) {
    m_name = name;
    m_vertexPath.clear();
    m_fragmentPath.clear();
    return build(vertexSource, fragmentSource, m_name);
}

bool Shader::build(const std::string& vertexSource,
                   const std::string& fragmentSource,
                   const std::string& label) {
    std::string error;
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource, label + " (vertex)", error);
    if (vertex == 0) {
        m_error = error;
        logError(m_error);
        return false;
    }

    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource, label + " (fragment)", error);
    if (fragment == 0) {
        glDeleteShader(vertex);
        m_error = error;
        logError(m_error);
        return false;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        glDeleteProgram(program);
        m_error = label + " link failed:\n" + log + "\n";
        logError(m_error);
        return false;
    }

    if (m_program != 0) {
        glDeleteProgram(m_program);
    }
    m_program = program;
    m_locations.clear();
    m_error.clear();
    return true;
}

void Shader::bind() const {
    glUseProgram(m_program);
}

void Shader::pollHotReload(double deltaSeconds) {
    if (!m_hotReload || m_vertexPath.empty() || m_fragmentPath.empty()) {
        return;
    }
    m_pollTimer += deltaSeconds;
    if (m_pollTimer < 0.4) {
        return;
    }
    m_pollTimer = 0.0;

    std::error_code ec;
    const auto vertexWrite = std::filesystem::last_write_time(m_vertexPath, ec);
    if (ec) {
        return;
    }
    const auto fragmentWrite = std::filesystem::last_write_time(m_fragmentPath, ec);
    if (ec) {
        return;
    }
    if (vertexWrite == m_vertexWrite && fragmentWrite == m_fragmentWrite) {
        return;
    }

    logInfo("reloading shader: " + m_name);
    loadFiles(m_vertexPath, m_fragmentPath, m_name);
}

GLint Shader::location(const char* uniform) {
    if (m_program == 0) {
        return -1;
    }
    const auto found = m_locations.find(uniform);
    if (found != m_locations.end()) {
        return found->second;
    }
    const GLint value = glGetUniformLocation(m_program, uniform);
    m_locations.emplace(uniform, value);
    return value;
}

void Shader::set(const char* uniform, int value) {
    glUniform1i(location(uniform), value);
}

void Shader::set(const char* uniform, float value) {
    glUniform1f(location(uniform), value);
}

void Shader::set(const char* uniform, glm::vec2 value) {
    glUniform2fv(location(uniform), 1, &value.x);
}

void Shader::set(const char* uniform, glm::vec3 value) {
    glUniform3fv(location(uniform), 1, &value.x);
}

void Shader::set(const char* uniform, glm::vec4 value) {
    glUniform4fv(location(uniform), 1, &value.x);
}

void Shader::set(const char* uniform, const glm::mat4& value) {
    glUniformMatrix4fv(location(uniform), 1, GL_FALSE, &value[0][0]);
}

void Shader::set(const char* uniform, const std::vector<glm::vec4>& values) {
    if (!values.empty()) {
        glUniform4fv(location(uniform), static_cast<GLsizei>(values.size()), &values[0].x);
    }
}

void Shader::setArray3(const char* uniform, const std::vector<glm::vec3>& values) {
    if (!values.empty()) {
        glUniform3fv(location(uniform), static_cast<GLsizei>(values.size()), &values[0].x);
    }
}

void Shader::setArray1(const char* uniform, const std::vector<float>& values) {
    if (!values.empty()) {
        glUniform1fv(location(uniform), static_cast<GLsizei>(values.size()), values.data());
    }
}

} // namespace artkit
