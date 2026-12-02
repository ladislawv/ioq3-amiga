uniform sampler2D u_DiffuseMap;

uniform int       u_AlphaTest;

varying vec2      var_Tex1;
varying vec4      var_Color;

#if defined(DLIGHT_COUNT)
// ogles2 (code/amiga-gl2): DLIGHT_COUNT lights in one pass (tr_shade.c,
// ProjectDlightTexture), drawn with the same blend.
#if DLIGHT_COUNT >= 2
varying vec2      var_Tex2;
varying vec4      var_Color2;
#endif
#if DLIGHT_COUNT >= 3
varying vec2      var_Tex3;
varying vec4      var_Color3;
#endif
#if DLIGHT_COUNT >= 4
varying vec2      var_Tex4;
varying vec4      var_Color4;
#endif

// what one light's pass sends to the blender: the hardware clamps it
vec4 DlightTexel(vec2 tex, vec4 lightColor)
{
	vec4 color = texture2D(u_DiffuseMap, tex);

	return clamp(vec4(color.rgb * lightColor.rgb, color.a * lightColor.a), 0.0, 1.0);
}

void main()
{
	// separate passes give dst * (1 + c1) * (1 + c2) ...; one pass gives
	// dst * (1 + f), so f = (1 + c1) * (1 + c2) ... - 1, accumulated so that
	// a light adding nothing (c = 0) leaves f unchanged.  The blender clamps
	// f to 1, so where lights overlap the result is darker than separate
	// passes: tr_shade.c groups only lights that never reach the same pixel.
	vec4 f = DlightTexel(var_Tex1, var_Color);
	vec4 c;
#if DLIGHT_COUNT >= 2
	c = DlightTexel(var_Tex2, var_Color2);
	f += c + f * c;
#endif
#if DLIGHT_COUNT >= 3
	c = DlightTexel(var_Tex3, var_Color3);
	f += c + f * c;
#endif
#if DLIGHT_COUNT >= 4
	c = DlightTexel(var_Tex4, var_Color4);
	f += c + f * c;
#endif

	// No discard where f is 0, unlike the single-light pass: the blend
	// leaves the pixel as it was (dst * (1 + 0), or dst + 0 for additive
	// lights), and a shader that can discard turns the GPU's early depth test
	// off, so every hidden pixel of the surface would be shaded too.
	gl_FragColor = f;
}
#else
void main()
{
	vec4 color = texture2D(u_DiffuseMap, var_Tex1);

	float alpha = color.a * var_Color.a;
	if (u_AlphaTest == 1)
	{
		if (alpha == 0.0)
			discard;
	}
	else if (u_AlphaTest == 2)
	{
		if (alpha >= 0.5)
			discard;
	}
	else if (u_AlphaTest == 3)
	{
		if (alpha < 0.5)
			discard;
	}
	
	gl_FragColor.rgb = color.rgb * var_Color.rgb;
	gl_FragColor.a = alpha;
}
#endif
