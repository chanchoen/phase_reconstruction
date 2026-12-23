# stb functions have external linkage, and another library in the program (tinygltf, for example) can
# bring its own copy. The prefix keeps the two apart, whatever the link order.
set(kStbSymbolDefinitions)
foreach(kStbFunction
    stbi_convert_iphone_png_to_rgb
    stbi_convert_iphone_png_to_rgb_thread
    stbi_failure_reason
    stbi_flip_vertically_on_write
    stbi_hdr_to_ldr_gamma
    stbi_hdr_to_ldr_scale
    stbi_image_free
    stbi_info_from_callbacks
    stbi_info_from_memory
    stbi_is_16_bit_from_callbacks
    stbi_is_16_bit_from_memory
    stbi_is_hdr_from_callbacks
    stbi_is_hdr_from_memory
    stbi_ldr_to_hdr_gamma
    stbi_ldr_to_hdr_scale
    stbi_load_16_from_callbacks
    stbi_load_16_from_memory
    stbi_load_from_callbacks
    stbi_load_from_memory
    stbi_loadf_from_callbacks
    stbi_loadf_from_memory
    stbi_set_flip_vertically_on_load
    stbi_set_flip_vertically_on_load_thread
    stbi_set_unpremultiply_on_load
    stbi_set_unpremultiply_on_load_thread
    stbi_write_bmp_to_func
    stbi_write_force_png_filter
    stbi_write_jpg_to_func
    stbi_write_png_compression_level
    stbi_write_png_to_func
    stbi_write_png_to_mem
    stbi_write_tga_to_func
    stbi_write_tga_with_rle
    stbi_zlib_compress
    stbi_zlib_decode_buffer
    stbi_zlib_decode_malloc
    stbi_zlib_decode_malloc_guesssize
    stbi_zlib_decode_malloc_guesssize_headerflag
    stbi_zlib_decode_noheader_buffer
    stbi_zlib_decode_noheader_malloc
)
    list(APPEND kStbSymbolDefinitions "${kStbFunction}=phase_${kStbFunction}")
endforeach()

# The sources that see the stb headers. They leave the precompiled header, which has no prefix.
foreach(kStbSource image_reader image_writer rgb_image_jpeg_converter stb_implementation)
    set_source_files_properties("${PROJECT_SOURCE_DIR}/src/core/io/image/${kStbSource}.cc"
        PROPERTIES
            COMPILE_DEFINITIONS "${kStbSymbolDefinitions}"
            SKIP_PRECOMPILE_HEADERS ON
    )
endforeach()
