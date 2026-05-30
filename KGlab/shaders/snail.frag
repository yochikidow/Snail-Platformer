uniform sampler2D tex;
uniform float glow;
varying vec2 texCoord;

void main(void) {
    vec4 color = texture2D(tex, texCoord);
    vec4 glow_color = vec4(0.5, 0.3, 0.2, 0.9);
    vec4 new_color = color - vec4(0.05, 0.15, 0.25, 0.0) + glow * glow_color;
    gl_FragColor = new_color;
}