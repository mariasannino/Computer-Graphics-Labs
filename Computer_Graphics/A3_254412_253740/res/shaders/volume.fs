#version 330 core //task 1 and two.

in vec3 v_position;
in vec3 v_world_position;

uniform vec3 u_camera_position;
uniform mat4 u_model;

uniform float u_absorption;
uniform vec3 u_background;

uniform float u_step_length; //task2
uniform int u_volume_type; //task2
uniform int u_shader_type; // task 2

// TASK 2: Add noise parameters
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
    // Step 1 TASK 1: Haere we initialize  the ray.
    vec3 ray_origin = u_camera_position; //the origin that starts at the camera position.
    vec3 ray_dir = normalize(v_world_position - u_camera_position); //direction of the ray from the origin to the current fragment or pixel.
    
    //Step 2 TASK 1: We here implement the task two that with what wec omputed before we compute intersections with volume auxiliary geometry.
    //here we are defininf the volume boundaries from -1 to 1 in local space. That is the simplest box that bounds the volume.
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
    
   
    
    // HOMOGENEOUS VOLUME (Task 1 )
    // Constant absorption throughout the entire volume no ray marching neded.
    if (u_volume_type == 0) { //this condition we put it when we started implementing task 2 that we differentiated homogeneous and heterogeneous volumes type = 0 are homogeneous volumes.
        
        // Step 3 TASK 1: In here we compute the optical thickness τ:
        float distance = t_exit - t_entry; // the distance (tb-ta)
        float optical_thickness = u_absorption * distance; //multiplied by the absorption coefficient µa that when it has an horizontal line up is because is constant µa(t).
        
        //Step 4 TASK 1:  here we compute the  transmittance T that is the fraction of light that survives:
        float transmittance = exp(-optical_thickness); // it is equal to e^-τ
        
        // Step 5 TASK 1:  here we compute the  final pixel color: L(t) = B * T that is to join all the steps.
        vec3 color = u_background * transmittance; //Here we are computing the final only-abosrption model that is the background color multiplied by the transmittance so it is as a result as we pass thorugh the volume how much light is absorved (from the background) until we get out of the volume. 
        FragColor = vec4(color, 1.0); // assign the color.
    }
    
    // HETEROGENEOUS VOLUME (Task 2 that we implement ray marching)
    // // In task 2 we learn to render heterogeneous volumes where density varies, so we use ray marching to sample different absorption at each step
    else {
        float optical_thickness = 0.0; //we start with zero optical thickness to accumulate
        float t_current = t_entry; //we start ray marching from where the ray enters the volume
        
        // we sample the volume at regular intervals along the ray until we arrive at texit.
        while (t_current < t_exit) {
            // this is where we are in the volume right now that is the ray equation at t.
            vec3 sample_pos = ray_origin + ray_dir * t_current;
            
            //Get density from 3D noise at this position
            // we use the fbm function
            float raw_density = fbm(sample_pos * u_noise_scale);
            float density = max(raw_density, 0.0); // we cut values less than zero.
            
            // we sample the absoprtion coefficient at this position that varies based on the density.
            float sample_absorption = u_absorption * density;
            
            // then we acumulate the optical thickness that is the sum of all the absoprtion at each position multiplied by the step lenght.
            optical_thickness += sample_absorption * u_step_length;
            
            // we get to the next sample position.
            t_current += u_step_length;
        }
        
        // finally we compute the  final transmittance and color
        // Beer-Lambert law: transmittance = e^(-optical_thickness)
        float transmittance = exp(-optical_thickness);
        vec3 color = u_background * transmittance;
        FragColor = vec4(color, 1.0);
    }
}
