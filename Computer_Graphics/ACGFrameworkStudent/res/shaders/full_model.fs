#version 330 core // Lab 2: Full scattering model with phase functions

// Input from vertex shader
in vec3 v_world_position; // World space position (not used)
in vec3 v_position;       // Local position in volume space (-1 to 1)

// Camera and transformation
uniform vec3 u_camera_position; // World space camera position
uniform mat4 u_model;           // Model matrix for coordinate transforms

// Basic volume properties
uniform float u_absorption;     // Absorption coefficient μₐ
uniform vec3 u_background;      // Background color B
uniform float u_step_length;    // Primary ray marching step size
uniform vec3 u_emission_color;  // Emitted color Lₑ

// Volume data source parameters
uniform float u_noise_scale;    // Noise frequency scaling
uniform float u_noise_detail;   // Noise octave count
uniform sampler3D u_texture;    // 3D texture for VDB data
uniform int u_volume_source;    // 0=Constant, 1=3D Noise, 2=VDB File

// Light and scattering uniforms (Lab 2 Task 2)
uniform vec3 u_light_position;        // World space light position
uniform float u_light_intensity;      // Light brightness multiplier
uniform vec4 u_light_color;           // Light color (RGBA)
uniform vec3 u_local_light_position;  // Light position in volume local space
uniform float u_scattering_coefficient; // μₛ - scattering coefficient
uniform int u_light_steps;            // Steps for secondary light ray marching

// Phase function parameter (Lab 2 Task 3)
uniform float u_phase_g;              // Henyey-Greenstein asymmetry factor

// Output color
out vec4 FragColor;

// Ray-AABB intersection function
// Computes entry and exit points of ray with axis-aligned bounding box
vec2 intersectAABB(vec3 ray_origin, vec3 ray_dir, vec3 box_min, vec3 box_max) {
    vec3 tMin = (box_min - ray_origin) / ray_dir;
    vec3 tMax = (box_max - ray_origin) / ray_dir;
    vec3 t1 = min(tMin, tMax);
    vec3 t2 = max(tMin, tMax);
    float t_entry = max(max(t1.x, t1.y), t1.z);
    float t_exit = min(min(t2.x, t2.y), t2.z);
    return vec2(t_entry, t_exit);
}

// Simple 3D hash-based noise function
float noise(vec3 p) {
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

// Fractal Brownian Motion - multi-octave noise
float fbm(vec3 p) {
    float value = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < int(u_noise_detail); i++) {
        value += amplitude * noise(p);
        p *= 2.0;         // Increase frequency
        amplitude *= 0.5; // Decrease amplitude
    }
    return max(value, 0.0);
}

// Unified density sampling function
// Returns density at given position based on current volume source
float getDensity(vec3 sample_pos) {
    if (u_volume_source == 0) { // CONSTANT DENSITY
        return 1.0; // Uniform density
    }
    else if (u_volume_source == 1) { // 3D NOISE
        vec3 scaled_pos = sample_pos * u_noise_scale;
        return fbm(scaled_pos); // Fractal noise density
    }
    else if (u_volume_source == 2) { // VDB FILE
        vec3 tex_coord = (sample_pos + 1.0) * 0.5; // [-1,1] -> [0,1] from local space to texture space
        return texture(u_texture, tex_coord).r; // Sample 3D texture
    }
    return 0.0; // Default: no density
}

// Lab 2 Task 3: Henyey-Greenstein phase function
// Models light scattering direction in participating media
// Input: cos_theta = cosine of angle between view and light directions
//        g = asymmetry factor (-1 to 1)
// Output: phase function value (probability density)
float phaseFunctionHG(float cos_theta, float g)
{
    float g2 = g * g; // g squared
    float denominator = 1.0 + g2 - 2.0 * g * cos_theta; // Denominator term
    
    // Avoid division by zero
    if (denominator <= 0.0) {
        return 1.0 / (4.0 * 3.14159265); // Return isotropic in case that is what we had before as phase value in task 2.
    }
    
    // Henyey-Greenstein formula:
    // P(θ) = (1/4π) × (1 - g²) / (1 + g² - 2g·cosθ)^(3/2)
    return (1.0 / (4.0 * 3.14159265)) * ((1.0 - g2) / pow(denominator, 1.5));
}

void main()
{
    // Step 1: Transform to volume local space for consistent sampling
    mat4 inverseModel = inverse(u_model); // Get world-to-local transform
    
    // Transform camera position to volume local space
    vec4 temp = inverseModel * vec4(u_camera_position, 1.0);
    vec3 local_camera_pos = vec3(temp.x / temp.w, temp.y / temp.w, temp.z / temp.w);
    vec3 ray_origin = local_camera_pos; // Ray starts at local camera position
    vec3 ray_dir = normalize(v_position - local_camera_pos); // Direction to fragment
    
    // Step 2: Compute ray-volume intersections
    vec3 box_min = vec3(-1.0); // Volume bounds in local space
    vec3 box_max = vec3(1.0);
    
    vec2 intersections = intersectAABB(ray_origin, ray_dir, box_min, box_max);
    float t_entry = intersections.x; // Entry distance
    float t_exit = intersections.y;  // Exit distance
    
    // Check for missed volume or volume behind camera
    if (t_exit < 0.0 || t_entry > t_exit) {
        FragColor = vec4(u_background, 1.0); // Show background
        return;
    }
    
    // Ensure ray starts at or in front of camera
    t_entry = max(t_entry, 0.0);
    
    // FULL VOLUME RENDERING WITH SCATTERING (Lab 2)
    
    vec3 final_color = vec3(0.0);           // Accumulated color
    float optical_thickness_to_eye = 0.0; // Optical thickness to camera
    float t_current = t_entry + u_step_length * 0.5; // Start at first step midpoint
    
    // MAIN RAY MARCHING LOOP - through viewing ray
    while (t_current < t_exit) {
        vec3 sample_pos = ray_origin + ray_dir * t_current; // Current sample position
        float density = getDensity(sample_pos); // Sample density at position
        
        // Only process samples with non-zero density (optimization)
        if (density > 0.0) {
            // LAB 2 TASK 2: SCATTERING IMPLEMENTATION
            
            // 1. Generate secondary ray from sample point towards light source
            vec3 ray_to_light = normalize(u_local_light_position - sample_pos);
            
            // 2. Find intersection of light ray with volume bounds
            // We only need the exit point since we're starting inside the volume
            vec2 light_intersections = intersectAABB(sample_pos, ray_to_light, box_min, box_max);
            float light_t_exit = light_intersections.y; // Distance to volume boundary
            
            // 3. Ray march towards light to compute light transmittance
            // This calculates how much light reaches the sample point
            float light_step_size = light_t_exit / float(u_light_steps); // Light ray step size
            float optical_thickness_to_light = 0.0; // Accumulated thickness to light
            float light_t_current = 0.0; // Current position along light ray
            
            // SECONDARY RAY MARCHING - from sample to light source
            for (int j = 0; j < u_light_steps && light_t_current < light_t_exit; j++) {
                vec3 light_sample_pos = sample_pos + ray_to_light * light_t_current;
                float light_density = getDensity(light_sample_pos); // Density towards light
                
                if (light_density > 0.0) {
                    // Accumulate optical thickness towards light source
                    // Δτ_light = μₐ × density × step_size
                    optical_thickness_to_light += u_absorption * light_density * light_step_size;
                }
                
                light_t_current += light_step_size; // Advance along light ray
                
                // Early termination: if too opaque, light won't penetrate further
                if (optical_thickness_to_light > 3.0) break; //95%  absorption
            }
            
            // 4. Compute light transmittance using Beer-Lambert law
            // T_light = exp(-τ_light) - fraction of light that reaches sample
            float light_transmittance = exp(-optical_thickness_to_light);
            
            // 5. Compute in-scattered light using phase function
            // Lab 2 Task 2: Simple isotropic phase function
            // float phase = 1.0 / (4.0 * 3.14159265); // Equal in all directions
            
            // Lab 2 Task 3: Henyey-Greenstein phase function
            float cos_theta = dot(-ray_dir, ray_to_light); // Angle between view and light
            float phase = phaseFunctionHG(cos_theta, u_phase_g);
            
            // In-scattered radiance: Lₛ = Light_Color × Intensity × Phase × Transmittance
            vec3 scattered_light = u_light_color.rgb * u_light_intensity * phase * light_transmittance;
            
            // 6. Compute coefficients at this sample point
            float absorption_coef = u_absorption * density;        // μₐ = base × density
            float scattering_coef = u_scattering_coefficient * density; // μₛ = base × density
            float extinction_coef = absorption_coef + scattering_coef; // μₜ = μₐ + μₛ
            
            // 7. Compute light contributions at this sample
            vec3 emitted_light = u_emission_color * absorption_coef;     // Self-emission
            vec3 in_scattered_light = scattered_light * scattering_coef; // Scattered light
            
            // 8. Total light generated at this sample
            // (Emission + In-scattering) × Step_Length
            vec3 sample_light = (emitted_light + in_scattered_light) * u_step_length;
            
            // 9. Accumulate with transmittance to eye
            // Contribution is attenuated by optical thickness to camera
            float transmittance_to_eye = exp(-optical_thickness_to_eye);
            final_color += sample_light * transmittance_to_eye;
            
            // 10. Update optical thickness for next sample towards eye
            // Δτ_eye = extinction_coef × step_length
            optical_thickness_to_eye += extinction_coef * u_step_length;
        }
        
        // Advance to next sample along primary ray
        t_current += u_step_length;
        
        // Early termination: if too opaque, nothing behind will be visible
        if (optical_thickness_to_eye > 3.0) break; // 95% absorption threshold
    }
    
    // Add background contribution: B × T(0,t_exit)
    // Background light transmitted through entire volume
    float transmittance_through_volume = exp(-optical_thickness_to_eye);
    final_color += u_background * transmittance_through_volume;
    
    // Final pixel color with full scattering and emission
    FragColor = vec4(final_color, 1.0);
}
