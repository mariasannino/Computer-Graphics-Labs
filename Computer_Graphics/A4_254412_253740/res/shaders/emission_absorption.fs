#version 330 core //Lab 1 Task 3: Emission-Absorption model

// Input from vertex shader
in vec3 v_world_position; // World space position (unused in this shader)
in vec3 v_position; // Local position in volume space (-1 to 1)

// Camera and transformation uniforms
uniform vec3 u_camera_position; // World space camera position
uniform mat4 u_model;  // Model matrix (used for coordinate transformation)

// Volume rendering parameters
uniform float u_absorption; // Absorption coefficient μₐ
uniform vec3 u_background; // Background color B
uniform float u_step_length;  // Step size Δt for ray marching
uniform vec3 u_emission_color; // Emitted color Lₑ (volume self-illumination)

// Noise parameters for heterogeneous volumes
uniform float u_noise_scale;  // Scale factor for noise frequency
uniform float u_noise_detail;  // Number of octaves for noise detail

// Volume data source
uniform sampler3D u_texture;  // 3D texture for VDB volume data
uniform int u_volume_source;   // 0=Constant, 1=3D Noise, 2=VDB File

// Output color
out vec4 FragColor;


vec2 intersectAABB(vec3 ray_origin, vec3 ray_dir, vec3 box_min, vec3 box_max) {
    vec3 tMin = (box_min - ray_origin) / ray_dir;
    vec3 tMax = (box_max - ray_origin) / ray_dir;
    vec3 t1 = min(tMin, tMax);
    vec3 t2 = max(tMin, tMax);
    float t_entry = max(max(t1.x, t1.y), t1.z);
    float t_exit = min(min(t2.x, t2.y), t2.z);
    return vec2(t_entry, t_exit);
}


float noise(vec3 p) {
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

float fbm(vec3 p) {
    float value = 0.0;
    float amplitude = 0.5;
    
    // We loop through multiple octaves based on the uniform u_noise_detail.
    for (int i = 0; i < int(u_noise_detail); i++) {
        value += amplitude * noise(p);
        p *= 2.0;
        amplitude *= 0.5;
    }
    
    // Return values greater than zero.
    return max(value, 0.0);
}

void main()
{
    // Step 1: Transform camera position to volume's local coordinate space
       // This allows ray marching in the volume's local space [-1,1]
   
    mat4 inverseModel = inverse(u_model); // Get inverse model matrix
    vec4 temp = inverseModel * vec4(u_camera_position, 1.0); // Transform camera position
    vec3 local_camera_pos = vec3(temp.x / temp.w, temp.y / temp.w, temp.z / temp.w); // Perspective divide
    vec3 ray_origin = local_camera_pos; // Ray starts at camera in local space
    vec3 ray_dir = normalize(v_position - local_camera_pos); // Direction to current fragment
    
    // Step 2: Compute intersections with volume bounding box in local space
    // Volume is defined as a unit cube from -1 to 1 in local space
    vec3 box_min = vec3(-1.0); // Minimum corner (-1, -1, -1)
    vec3 box_max = vec3(1.0);// Maximum corner (1, 1, 1)
    
    // Find where ray enters and exits the volume
    vec2 intersections = intersectAABB(ray_origin, ray_dir, box_min, box_max);
    float t_entry = intersections.x; // Distance to entry point
    float t_exit = intersections.y; // Distance to exit point
    
    // Check if ray misses volume entirely or volume is behind camera
    if (t_exit < 0.0 || t_entry > t_exit) {
        FragColor = vec4(u_background, 1.0); // Show  background color
        return;
    }
    
    // Ensure ray starts at or in front of camera (avoid negative t values)
    t_entry = max(t_entry, 0.0);
    
    // TASK 3: EMISSION-ABSORPTION MODEL IMPLEMENTATION
    // Implements the full emission-absorption model:
    
    vec3 final_color = vec3(0.0);// Accumulated color from volume emission
    float optical_thickness_to_eye = 0.0; // Accumulated optical thickness from sample to eye
    float t_current = t_entry + u_step_length * 0.5;// Start ray marching at midpoint of first step for better sampling
    
    // Ray marching loop - numerically integrate through the volume
    while (t_current < t_exit) {
        // Current sample position in volume's local space
        vec3 sample_pos = ray_origin + ray_dir * t_current;
        
        // Get density at current sample position based on volume source
        float density = 0.0;

        if (u_volume_source == 0) { // // CONSTANT DENSITY
            density = 1.0; // Uniform density throughout volume
        }
        else if (u_volume_source == 1) { // 3D NOISE
            vec3 scaled_pos = sample_pos * u_noise_scale; // Scale for noise frequency
            density = fbm(scaled_pos); // Get fractal noise value
        }
        else if (u_volume_source == 2) { // VDB FILE
            // Transform from local space [-1,1] to texture space [0,1]
            vec3 tex_coord = (sample_pos + 1.0) * 0.5;
            density = texture(u_texture, tex_coord).r; // Sample 3D texture (red channel)
        }
     
        
        // Compute absorption coefficient at this sample: μₐ(t') = u_absorption × density(t')
        float sample_absorption = u_absorption * density;
        
        // TASK 3: Compute emitted radiance: μₐ(t') × Lₑ(t')
        // This is how much light this sample point emits
        // Note: Emission is proportional to absorption (more dense = more emission)
        vec3 emitted_radiance = u_emission_color * sample_absorption;
        
        // TASK 3: Compute transmittance from sample to eye: T(t',t) exp(-optical_thickness_to_eye)
        // This tells us how much light from this sample reaches the camera
        // Based on Beer-Lambert law with accumulated optical thickness
        float transmittance_sample_to_eye = exp(-optical_thickness_to_eye);
        
        // TASK 3: Accumulate emission contribution using Riemann sum approximation
        // Contribution = Emitted_Radiance × Transmittance × Step_Length
        final_color += emitted_radiance * transmittance_sample_to_eye * u_step_length;
        
        // Accumulate optical thickness towards eye for next sample
                // Δτ = sample_absorption × Step_Length
        optical_thickness_to_eye += sample_absorption * u_step_length;
        
        // Move to the next sample position along the ray
        t_current += u_step_length;
    }
    
    // TASK 3: Add background contribution: B × T(0,t_exit)
    // This is the background light transmitted through the entire volume
    // T(0,t_exit) = exp(-optical_thickness_through_entire_volume)
    float transmittance_through_volume = exp(-optical_thickness_to_eye);
    final_color += u_background * transmittance_through_volume;
    
    // Final pixel color - combination of volume emission and transmitted background
    FragColor = vec4(final_color, 1.0);
}
