#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "artkit/gl.hpp"

namespace artkit {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool loadFiles(const std::string& vertexPath,
                   const std::string& fragmentPath,
                   const std::string& name = {});
    bool loadSource(const std::string& vertexSource,
                    const std::string& fragmentSource,
                    const std::string& name = {});

    void bind() const;
    GLuint id() const { return m_program; }
    bool valid() const { return m_program != 0; }

    void setHotReload(bool enabled) { m_hotReload = enabled; }
    void pollHotReload(double deltaSeconds);

    const std::string& error() const { return m_error; }
    bool hasError() const { return !m_error.empty(); }
    const std::string& name() const { return m_name; }

    void set(const char* uniform, int value);
    void set(const char* uniform, float value);
    void set(const char* uniform, glm::vec2 value);
    void set(const char* uniform, glm::vec3 value);
    void set(const char* uniform, glm::vec4 value);
    void set(const char* uniform, const glm::mat4& value);
    void set(const char* uniform, const std::vector<glm::vec4>& values);
    void setArray3(const char* uniform, const std::vector<glm::vec3>& values);
    void setArray1(const char* uniform, const std::vector<float>& values);

private:
    GLint location(const char* uniform);
    bool build(const std::string& vertexSource,
               const std::string& fragmentSource,
               const std::string& label);
    void destroy();

    GLuint m_program = 0;
    std::string m_name;
    std::string m_error;
    std::string m_vertexPath;
    std::string m_fragmentPath;
    std::filesystem::file_time_type m_vertexWrite{};
    std::filesystem::file_time_type m_fragmentWrite{};
    bool m_hotReload = true;
    double m_pollTimer = 0.0;
    std::unordered_map<std::string, GLint> m_locations;
};

} // namespace artkit
