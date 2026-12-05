#include "shaderprogram.h"
#include "../utils/shaderloader.h"

void ShaderProgram::load(const char *vertexPath, const char *fragmentPath) {
    m_id = ShaderLoader::createShaderProgram(vertexPath, fragmentPath);
}

void ShaderProgram::destroy() {
    glDeleteProgram(m_id);
}

void ShaderProgram::bind() const {
    glUseProgram(m_id);
}

void ShaderProgram::unbind() const {
    glUseProgram(0);
}

void ShaderProgram::setInt(const std::string &name, int value) const {
    glUniform1i(glGetUniformLocation(m_id, name.c_str()), value);
}

void ShaderProgram::setFloat(const std::string &name, float value) const {
    glUniform1f(glGetUniformLocation(m_id, name.c_str()), value);
}

void ShaderProgram::setVec3(const std::string &name, const glm::vec3 &value) const {
    glUniform3fv(glGetUniformLocation(m_id, name.c_str()), 1, &value[0]);
}

void ShaderProgram::setMat3(const std::string &name, const glm::mat3 &value) const {
    glUniformMatrix3fv(glGetUniformLocation(m_id, name.c_str()), 1, GL_FALSE, &value[0][0]);
}

void ShaderProgram::setMat4(const std::string &name, const glm::mat4 &value) const {
    glUniformMatrix4fv(glGetUniformLocation(m_id, name.c_str()), 1, GL_FALSE, &value[0][0]);
}

void ShaderProgram::setVec2(const std::string &name, const glm::vec2 &value) const {
    glUniform2fv(glGetUniformLocation(m_id, name.c_str()), 1, &value[0]);
}

void ShaderProgram::setMat4Array(const std::string &name, const glm::mat4 *values, int count) const {
    glUniformMatrix4fv(glGetUniformLocation(m_id, name.c_str()), count, GL_FALSE, &values[0][0][0]);
}
