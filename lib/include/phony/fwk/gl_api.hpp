#pragma once

#include <SDL.h>
#include <glad/gl.h>

namespace phony {

struct gl_capabilities {
   int major{};
   int minor{};
   int max_texture_units{};
   int max_samples{1};
   bool khr_debug{};
};

// Context-local OpenGL entry points loaded through SDL after context creation.
// Kept behind this boundary so renderer code never calls platform loaders directly.
class gl_api {
 public:
   void load();
   [[nodiscard]] bool khr_debug_available() const noexcept;
   [[nodiscard]] const gl_capabilities& capabilities() const noexcept;

   PFNGLCREATESHADERPROC create_shader{};
   PFNGLSHADERSOURCEPROC shader_source{};
   PFNGLCOMPILESHADERPROC compile_shader{};
   PFNGLGETSHADERIVPROC get_shader_iv{};
   PFNGLGETSHADERINFOLOGPROC get_shader_info_log{};
   PFNGLDELETESHADERPROC delete_shader{};
   PFNGLCREATEPROGRAMPROC create_program{};
   PFNGLATTACHSHADERPROC attach_shader{};
   PFNGLLINKPROGRAMPROC link_program{};
   PFNGLGETPROGRAMIVPROC get_program_iv{};
   PFNGLGETPROGRAMINFOLOGPROC get_program_info_log{};
   PFNGLDELETEPROGRAMPROC delete_program{};
   PFNGLUSEPROGRAMPROC use_program{};
   PFNGLGETUNIFORMLOCATIONPROC get_uniform_location{};
   PFNGLUNIFORMMATRIX4FVPROC uniform_matrix_4fv{};
   PFNGLUNIFORM4FPROC uniform_4f{};
   PFNGLUNIFORM3FPROC uniform_3f{};
   PFNGLUNIFORM1FPROC uniform_1f{};
   PFNGLUNIFORM1IPROC uniform_1i{};
   PFNGLGENVERTEXARRAYSPROC gen_vertex_arrays{};
   PFNGLBINDVERTEXARRAYPROC bind_vertex_array{};
   PFNGLDELETEVERTEXARRAYSPROC delete_vertex_arrays{};
   PFNGLGENBUFFERSPROC gen_buffers{};
   PFNGLBINDBUFFERPROC bind_buffer{};
   PFNGLBUFFERDATAPROC buffer_data{};
   PFNGLBUFFERSUBDATAPROC buffer_sub_data{};
   PFNGLDELETEBUFFERSPROC delete_buffers{};
   PFNGLBINDBUFFERBASEPROC bind_buffer_base{};
   PFNGLGETUNIFORMBLOCKINDEXPROC get_uniform_block_index{};
   PFNGLUNIFORMBLOCKBINDINGPROC uniform_block_binding{};
   PFNGLENABLEVERTEXATTRIBARRAYPROC enable_vertex_attrib_array{};
   PFNGLVERTEXATTRIBPOINTERPROC vertex_attrib_pointer{};
   PFNGLACTIVETEXTUREPROC active_texture{};
   PFNGLGENERATEMIPMAPPROC generate_mipmap{};
   PFNGLGENFRAMEBUFFERSPROC gen_framebuffers{};
   PFNGLBINDFRAMEBUFFERPROC bind_framebuffer{};
   PFNGLDELETEFRAMEBUFFERSPROC delete_framebuffers{};
   PFNGLFRAMEBUFFERTEXTURE2DPROC framebuffer_texture_2d{};
   PFNGLCHECKFRAMEBUFFERSTATUSPROC check_framebuffer_status{};
   PFNGLBLITFRAMEBUFFERPROC blit_framebuffer{};
   PFNGLGENRENDERBUFFERSPROC gen_renderbuffers{};
   PFNGLBINDRENDERBUFFERPROC bind_renderbuffer{};
   PFNGLDELETERENDERBUFFERSPROC delete_renderbuffers{};
   PFNGLRENDERBUFFERSTORAGEPROC renderbuffer_storage{};
   PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC renderbuffer_storage_multisample{};
   PFNGLFRAMEBUFFERRENDERBUFFERPROC framebuffer_renderbuffer{};
   PFNGLGENSAMPLERSPROC gen_samplers{};
   PFNGLDELETESAMPLERSPROC delete_samplers{};
   PFNGLBINDSAMPLERPROC bind_sampler{};
   PFNGLSAMPLERPARAMETERIPROC sampler_parameter_i{};
   PFNGLDEBUGMESSAGECALLBACKPROC debug_message_callback{};
   gl_capabilities capabilities_{};
 private:
   template <typename function> static function require(const char* name);
};

} // namespace phony
