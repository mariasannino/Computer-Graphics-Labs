#version 330 core //task 3 - Emission-Absorption model only

in vec3 v_world_position;

uniform vec3 u_camera_position;
uniform mat4 u_model;

uniform float u_absorption;
uniform vec3 u_background;
uniform float u_step_length;
uniform vec3 u_emission_color;

uniform float u_noise_scale;
uniform float u_noise_detail;

out vec4 FragColor;

// Reference [3]: Ray-AABB intersection
// This computes where rays enter and exit the volume cube in order to do step 2 of task1.
vec2 intersectAABB(vec3 ray_origin, vec3 ray_dir, vec3 box_min, vec3 box_max) {
    vec3 tMin = (box_min - ray_origin) / ray_dir;
    vec3 tMax = (box_max - ray_origin) / ray_dir;
    vec3 t1 = min(tMin, tMax);
    vec3 t2 = max(tMin, tMax);
    float t_entry = max(max(t1.x, t1.y), t1.z);
    float t_exit = min(min(t2.x, t2.y), t2.z);
    return vec2(t_entry, t_exit);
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
    // Step 1: Here we initialize the ray.
    vec3 ray_origin = u_camera_position; //the origin that starts at the camera position.
    vec3 ray_dir = normalize(v_world_position - u_camera_position); //direction of the ray from the origin to the current fragment or pixel.
    
    //Step 2: We compute intersections with volume auxiliary geometry.
    //here we are defining the volume boundaries from -1 to 1 in local space. That is the simplest box that bounds the volume.
    vec3 box_min = vec3(-1.0, -1.0, -1.0);
    vec3 box_max = vec3(1.0, 1.0, 1.0);
    
    vec2 intersections = intersectAABB(ray_origin, ray_dir, box_min, box_max); //we call the function that computes tmin and tmax in order to know where the ray enters and exits.
    float t_entry = intersections.x; //we save the variables
    float t_exit = intersections.y;
    
    // in here t_exit < 0.0  we check if the volume is behind the camera or if t_entry > t_exit there is no intersection with it then we return the background color.
    if (t_exit < 0.0 || t_entry > t_exit) {
        FragColor = vec4(u_background, 1.0);
        return;
    }
    
    // TASK 3: EMISSION-ABSORPTION MODEL ONLY
    // This shader only implements the emission-absorption model with ray marching
  
    
    vec3 final_color = vec3(0.0);        // we start with zero color to accumulate the emitted light
    float optical_thickness_to_eye = 0.0; // this accumulates how much light gets absorbed from each point to the camera
    float t_current = t_entry;           // we start ray marching from where the ray enters the volume
    
    // Ray marching loop - we sample the volume at regular intervals along the ray until we arrive at t_exit.
    while (t_current < t_exit) {
        // this is where we are in the volume right now that is the ray equation at t.
        vec3 sample_pos = ray_origin + ray_dir * t_current;
        
        //Get density from 3D noise at this position
        // we use the fbm function
        float raw_density = fbm(sample_pos * u_noise_scale);
        float density = max(raw_density, 0.0); // we cut values less than zero.
        
        // we sample the absorption coefficient at this position that varies based on the density.
        float sample_absorption = u_absorption * density;
        
        // TASK 3: Compute emitted radiance: μₐ(t') × Lₑ(t')
        // This is how much light this point emits
        vec3 emitted_radiance = u_emission_color * sample_absorption;
        
        // TASK 3: Compute transmittance from sample to eye: T(t',t)
        // This tells us how much light from this sample reaches the camera
        float transmittance_sample_to_eye = exp(-optical_thickness_to_eye);
        
        // TASK 3: Accumulate emission contribution using Riemann sum
        final_color += emitted_radiance * transmittance_sample_to_eye * u_step_length;
        
        // Accumulate optical thickness towards eye for next sample
        // we track how much light gets absorbed from here to the camera
        optical_thickness_to_eye += sample_absorption * u_step_length;
        
        // we get to the next sample position.
        t_current += u_step_length;
    }
    
    // TASK 3: Add background contribution: B × T(0,t)
    // This is the background light transmitted through the entire volume
    float transmittance_through_volume = exp(-optical_thickness_to_eye);
    final_color += u_background * transmittance_through_volume;
    
    // Final pixel color 
    FragColor = vec4(final_color, 1.0);
}
