#version 330 core //- Lab 1 Tasks 1 and 2

// Input from vertex shader
in vec3 v_position; // Local position (-1 to 1 in volume space)
in vec3 v_world_position; // World position

// Camera and transformation uniforms
uniform vec3 u_camera_position; // World space camera position
uniform mat4 u_model; // Model matrix (not used in this shader but kept for consistency)

// Volume rendering parameters
uniform float u_absorption; // Absorption coefficient μₐ
uniform vec3 u_background; // Background color B

// Lab 1 Task 2: Ray marching parameters
uniform float u_step_length; // Step size Δt for ray marching
uniform int u_volume_type; // 0 = homogeneous, 1 = heterogeneous
uniform int u_shader_type; // 0 = absorption, 1 = emission-absorption (not used here) 2=full_model also not used here

// Lab 1 Task 2: Noise parameters for heterogeneous volumes
uniform float u_noise_scale;  // Scale factor for noise frequency
uniform float u_noise_detail; // Number of octaves for noise detail

// Output color
out vec4 FragColor;



// Reference [3]: Ray-AABB intersection
// Computes where rays enter and exit the volume bounding box
// Input: ray origin, ray direction, box minimum, box maximum
// Output: vec2(t_entry, t_exit) - distances along ray
vec2 intersectAABB(vec3 ray_origin, vec3 ray_dir, vec3 box_min, vec3 box_max) {
    // Calculate intersection distances with each pair of planes
    vec3 tMin = (box_min - ray_origin) / ray_dir;
    vec3 tMax = (box_max - ray_origin) / ray_dir;
    // Find furthest entry and closest exit
    vec3 t1 = min(tMin, tMax);
    vec3 t2 = max(tMin, tMax);
    float t_entry = max(max(t1.x, t1.y), t1.z); // Ray enters at largest t1
    float t_exit = min(min(t2.x, t2.y), t2.z);
    return vec2(t_entry, t_exit); // Ray exits at smallest t2
}

// Reference [4]: Simple 3D Noise from reference
// https://gist.github.com/patriciogonzalezvivo/670c22f3966e662d2f83
// It creates random noise patterns extracted from the link above.
float noise(vec3 p) {
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

//to have more octaves of noise
float fbm(vec3 p) {
    float value = 0.0;
    float amplitude = 0.5;
    
    // We loop through multiple octaves that we choose.
    for (int i = 0; i < int(u_noise_detail); i++) {
        value += amplitude * noise(p);
        
        
        p *= 2.0;
        amplitude *= 0.5;
    }
    
   //here we return values that are larger than zero 
    return max(value, 0.0);
}

void main()
{
    // Step 1 Lab 1 Task 1: Initialize viewing ray
    vec3 ray_origin = u_camera_position; // Ray starts at camera position
    vec3 ray_dir = normalize(v_world_position - u_camera_position); // Direction to current fragment
    
    // Step 2 Lab 1 Task 1: Compute intersections with volume bounding box
    // Volume is defined in local space from -1 to 1 (unit cube)
    vec3 box_min = vec3(-1.0, -1.0, -1.0);
    vec3 box_max = vec3(1.0, 1.0, 1.0);
    
    // Find where ray enters and exits the volume
    vec2 intersections = intersectAABB(ray_origin, ray_dir, box_min, box_max); //we call the function that computes tmin and tmax in order to know where the ray enters and exits.
    float t_entry = intersections.x; // Distance to entry point
    float t_exit = intersections.y;  // Distance to exit point
    
    // Check if ray misses volume entirely
        // t_exit < 0: volume behind camera, t_entry > t_exit: no intersection
    if (t_exit < 0.0 || t_entry > t_exit) {
        FragColor = vec4(u_background, 1.0); // Show background color
        return;
    }
    
   
    
    // HOMOGENEOUS VOLUME (Lab 1 Task 1)
    // Constant density throughout volume - analytical solution
    if (u_volume_type == 0) {
        
        /// Step 3 Lab 1 Task 1: Compute optical thickness τ
        float distance = t_exit - t_entry; //// Path length through volume (t_b - t_a)
        float optical_thickness = u_absorption * distance; /// τ = μₐ × distance
        
        // Step 4 Lab 1 Task 1: Compute transmittance T using Beer-Lambert law
        float transmittance = exp(-optical_thickness); // T = e^(-τ)
        
        // Step 5 Lab 1 Task 1: Compute final pixel color
            // Only absorption model: L(t) = B × T(0,t)
        vec3 color = u_background * transmittance; // Background attenuated by volume
        FragColor = vec4(color, 1.0); // Output final color
    }
    
    // HETEROGENEOUS VOLUME (Lab 1 Task 2)
    // Varying density - requires numerical integration via ray marching
    else {
        float optical_thickness = 0.0; // Initialize accumulated optical thickness thickness to accumulate
        float t_current = t_entry; // Start ray marching at volume entry
        
        // Ray marching loop: sample volume at regular intervals
        while (t_current < t_exit) {
            // Current sample position in world space
            vec3 sample_pos = ray_origin + ray_dir * t_current;
            
            // Get density from 3D noise at this position
            float raw_density = fbm(sample_pos * u_noise_scale); // Scale position for noise frequency
            float density = max(raw_density, 0.0); // we cut values less than zero.
            
            // Compute absorption coefficient at this sample
                        // μₐ(sample) = u_absorption × density(sample)
            float sample_absorption = u_absorption * density;
            
            // Accumulate optical thickness: Δτ = μₐ(sample) × Δt
            optical_thickness += sample_absorption * u_step_length;
            
            // Advance to next sample position
            t_current += u_step_length;
        }
        
        // Compute final transmittance through entire volume
        float transmittance = exp(-optical_thickness); // T = e^(-τ_total)
        
        // Final color: background attenuated by accumulated transmittance
        vec3 color = u_background * transmittance;
        FragColor = vec4(color, 1.0);
    }
}
