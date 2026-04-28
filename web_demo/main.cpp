#include <cmath>
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <GLES3/gl3.h>


static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE g_ctx;
static GLuint g_program = 0;
static GLuint g_vao = 0;
static GLint g_time_loc = -1;
static GLint g_resolution_loc = -1;
static int g_width = 800;
static int g_height = 600;

static GLuint compile_shader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        emscripten_log(EM_LOG_ERROR, "Shader compile failed: %s", log);
    }
    return shader;
}

static GLuint create_program() {
    const char* vs = R"(
        #version 300 es
        precision highp float;
        layout(location = 0) in vec2 a_pos;
        void main() {
            gl_Position = vec4(a_pos, 0.0, 1.0);
        }
    )";

    const char* fs = R"(
        #version 300 es
        precision highp float;

        uniform vec2 u_resolution;
        uniform float u_time;
        out vec4 fragColor;

        float sdSphere(vec3 p, float r) {
            return length(p) - r;
        }

        float map(vec3 p) {
            vec3 q = p;
            q.xz *= mat2(cos(u_time * 0.35), -sin(u_time * 0.35), sin(u_time * 0.35), cos(u_time * 0.35));

            vec3 cell = floor(q * 4.0) / 4.0;
            float sphere = sdSphere(q - cell, 0.11);
            float ground = p.y + 0.7;
            return min(sphere, ground);
        }

        vec3 normal(vec3 p) {
            vec2 e = vec2(0.001, 0.0);
            return normalize(vec3(
                map(p + e.xyy) - map(p - e.xyy),
                map(p + e.yxy) - map(p - e.yxy),
                map(p + e.yyx) - map(p - e.yyx)
            ));
        }

        void main() {
            vec2 uv = (2.0 * gl_FragCoord.xy - u_resolution) / min(u_resolution.x, u_resolution.y);

            vec3 ro = vec3(2.8 * sin(u_time * 0.4), 1.2, 2.8 * cos(u_time * 0.4));
            vec3 ta = vec3(0.0, 0.2, 0.0);
            vec3 ww = normalize(ta - ro);
            vec3 uu = normalize(cross(vec3(0.0, 1.0, 0.0), ww));
            vec3 vv = cross(ww, uu);
            vec3 rd = normalize(uv.x * uu + uv.y * vv + 1.8 * ww);

            float t = 0.0;
            float d;
            bool hit = false;
            for (int i = 0; i < 100; ++i) {
                vec3 p = ro + rd * t;
                d = map(p);
                if (d < 0.001) {
                    hit = true;
                    break;
                }
                t += d;
                if (t > 30.0) break;
            }

            vec3 col = vec3(0.66, 0.85, 1.0) - 0.2 * uv.y;
            if (hit) {
                vec3 p = ro + rd * t;
                vec3 n = normal(p);
                vec3 light = normalize(vec3(0.5, 0.9, 0.2));
                float diff = max(dot(n, light), 0.0);
                float checker = step(0.5, fract((floor(p.x * 4.0) + floor(p.z * 4.0)) * 0.5));
                vec3 base = mix(vec3(0.18, 0.62, 0.95), vec3(0.25, 0.85, 0.5), checker);
                col = base * (0.2 + 0.8 * diff);
                col = mix(col, vec3(0.66, 0.85, 1.0), 1.0 - exp(-0.03 * t * t));
            }

            fragColor = vec4(pow(col, vec3(0.4545)), 1.0);
        }
    )";

    GLuint v = compile_shader(GL_VERTEX_SHADER, vs);
    GLuint f = compile_shader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);

    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        emscripten_log(EM_LOG_ERROR, "Program link failed: %s", log);
    }

    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

static void render() {
    double t = emscripten_get_now() * 0.001;
    glViewport(0, 0, g_width, g_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(g_program);
    glUniform1f(g_time_loc, static_cast<float>(t));
    glUniform2f(g_resolution_loc, static_cast<float>(g_width), static_cast<float>(g_height));

    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

static EM_BOOL on_resize(int, const EmscriptenUiEvent*, void*) {
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    g_width = static_cast<int>(w);
    g_height = static_cast<int>(h);
    emscripten_set_canvas_element_size("#canvas", g_width, g_height);
    return EM_TRUE;
}

int main() {
    EmscriptenWebGLContextAttributes attr;
    emscripten_webgl_init_context_attributes(&attr);
    attr.alpha = false;
    attr.depth = true;
    attr.stencil = false;
    attr.antialias = true;
    attr.majorVersion = 2;

    g_ctx = emscripten_webgl_create_context("#canvas", &attr);
    emscripten_webgl_make_context_current(g_ctx);

    g_program = create_program();
    g_time_loc = glGetUniformLocation(g_program, "u_time");
    g_resolution_loc = glGetUniformLocation(g_program, "u_resolution");

    glGenVertexArrays(1, &g_vao);
    glBindVertexArray(g_vao);

    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, EM_FALSE, on_resize);
    on_resize(0, nullptr, nullptr);

    emscripten_set_main_loop(render, 0, EM_TRUE);
    return 0;
}
