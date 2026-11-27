#include <phony/fwk/gl_api.hpp>

#include <stdexcept>
#include <string>

namespace phony {
template <typename function> function gl_api::require(const char* name) {
   const auto procedure = SDL_GL_GetProcAddress(name);
   if (procedure == nullptr) throw std::runtime_error(std::string("OpenGL function unavailable: ") + name);
   return reinterpret_cast<function>(procedure);
}

void gl_api::load() {
   if (gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress)) == 0) throw std::runtime_error("Unable to load OpenGL through GLAD");
   create_shader = glCreateShader;
   shader_source = require<PFNGLSHADERSOURCEPROC>("glShaderSource");
   compile_shader = require<PFNGLCOMPILESHADERPROC>("glCompileShader");
   get_shader_iv = require<PFNGLGETSHADERIVPROC>("glGetShaderiv");
   get_shader_info_log = require<PFNGLGETSHADERINFOLOGPROC>("glGetShaderInfoLog");
   delete_shader = require<PFNGLDELETESHADERPROC>("glDeleteShader");
   create_program = require<PFNGLCREATEPROGRAMPROC>("glCreateProgram");
   attach_shader = require<PFNGLATTACHSHADERPROC>("glAttachShader");
   link_program = require<PFNGLLINKPROGRAMPROC>("glLinkProgram");
   get_program_iv = require<PFNGLGETPROGRAMIVPROC>("glGetProgramiv");
   get_program_info_log = require<PFNGLGETPROGRAMINFOLOGPROC>("glGetProgramInfoLog");
   delete_program = require<PFNGLDELETEPROGRAMPROC>("glDeleteProgram");
   use_program = require<PFNGLUSEPROGRAMPROC>("glUseProgram");
   get_uniform_location = require<PFNGLGETUNIFORMLOCATIONPROC>("glGetUniformLocation");
   uniform_matrix_4fv = require<PFNGLUNIFORMMATRIX4FVPROC>("glUniformMatrix4fv");
   uniform_4f = require<PFNGLUNIFORM4FPROC>("glUniform4f");
   uniform_3f = require<PFNGLUNIFORM3FPROC>("glUniform3f");
   uniform_1f = require<PFNGLUNIFORM1FPROC>("glUniform1f");
   uniform_1i = require<PFNGLUNIFORM1IPROC>("glUniform1i");
   gen_vertex_arrays = require<PFNGLGENVERTEXARRAYSPROC>("glGenVertexArrays");
   bind_vertex_array = require<PFNGLBINDVERTEXARRAYPROC>("glBindVertexArray");
   delete_vertex_arrays = require<PFNGLDELETEVERTEXARRAYSPROC>("glDeleteVertexArrays");
   gen_buffers = require<PFNGLGENBUFFERSPROC>("glGenBuffers");
   bind_buffer = require<PFNGLBINDBUFFERPROC>("glBindBuffer");
   buffer_data = require<PFNGLBUFFERDATAPROC>("glBufferData");
   buffer_sub_data = require<PFNGLBUFFERSUBDATAPROC>("glBufferSubData");
   delete_buffers = require<PFNGLDELETEBUFFERSPROC>("glDeleteBuffers");
   bind_buffer_base = require<PFNGLBINDBUFFERBASEPROC>("glBindBufferBase");
   get_uniform_block_index = require<PFNGLGETUNIFORMBLOCKINDEXPROC>("glGetUniformBlockIndex");
   uniform_block_binding = require<PFNGLUNIFORMBLOCKBINDINGPROC>("glUniformBlockBinding");
   enable_vertex_attrib_array = require<PFNGLENABLEVERTEXATTRIBARRAYPROC>("glEnableVertexAttribArray");
   vertex_attrib_pointer = require<PFNGLVERTEXATTRIBPOINTERPROC>("glVertexAttribPointer");
   active_texture = require<PFNGLACTIVETEXTUREPROC>("glActiveTexture");
   generate_mipmap = require<PFNGLGENERATEMIPMAPPROC>("glGenerateMipmap");
   gen_framebuffers = require<PFNGLGENFRAMEBUFFERSPROC>("glGenFramebuffers");
   bind_framebuffer = require<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer");
   delete_framebuffers = require<PFNGLDELETEFRAMEBUFFERSPROC>("glDeleteFramebuffers");
   framebuffer_texture_2d = require<PFNGLFRAMEBUFFERTEXTURE2DPROC>("glFramebufferTexture2D");
   check_framebuffer_status = require<PFNGLCHECKFRAMEBUFFERSTATUSPROC>("glCheckFramebufferStatus");
   blit_framebuffer = require<PFNGLBLITFRAMEBUFFERPROC>("glBlitFramebuffer");
   gen_renderbuffers = require<PFNGLGENRENDERBUFFERSPROC>("glGenRenderbuffers");
   bind_renderbuffer = require<PFNGLBINDRENDERBUFFERPROC>("glBindRenderbuffer");
   delete_renderbuffers = require<PFNGLDELETERENDERBUFFERSPROC>("glDeleteRenderbuffers");
   renderbuffer_storage = require<PFNGLRENDERBUFFERSTORAGEPROC>("glRenderbufferStorage");
   renderbuffer_storage_multisample = require<PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC>("glRenderbufferStorageMultisample");
   framebuffer_renderbuffer = require<PFNGLFRAMEBUFFERRENDERBUFFERPROC>("glFramebufferRenderbuffer");
   gen_samplers = require<PFNGLGENSAMPLERSPROC>("glGenSamplers");
   delete_samplers = require<PFNGLDELETESAMPLERSPROC>("glDeleteSamplers");
   bind_sampler = require<PFNGLBINDSAMPLERPROC>("glBindSampler");
   sampler_parameter_i = require<PFNGLSAMPLERPARAMETERIPROC>("glSamplerParameteri");
   debug_message_callback = reinterpret_cast<PFNGLDEBUGMESSAGECALLBACKPROC>(SDL_GL_GetProcAddress("glDebugMessageCallback"));
   glGetIntegerv(GL_MAJOR_VERSION, &capabilities_.major);
   glGetIntegerv(GL_MINOR_VERSION, &capabilities_.minor);
   glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &capabilities_.max_texture_units);
   glGetIntegerv(GL_MAX_SAMPLES, &capabilities_.max_samples);
   if (capabilities_.max_samples < 1) capabilities_.max_samples = 1;
   capabilities_.khr_debug = debug_message_callback != nullptr;
}

bool gl_api::khr_debug_available() const noexcept { return debug_message_callback != nullptr; }
const gl_capabilities& gl_api::capabilities() const noexcept { return capabilities_; }
} // namespace phony
