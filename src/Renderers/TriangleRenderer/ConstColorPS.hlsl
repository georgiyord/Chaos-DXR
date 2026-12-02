struct PSInput {
  float4 position : SV_POSITION;
};

cbuffer RootConstants : register(b0) { int frameIdx; };

float4 main(PSInput inputPixel) : SV_TARGET {
  float4 redColor = float4(1.0, 0.0, 0.0, 1.0);
  float4 purpleColor = float4(1.0, 0.0, 1.0, 1.0);

  float step = (frameIdx % 10000) / 5000.0;
  if (step > 1.0)
    step = 2 - step;

  return lerp(redColor, purpleColor, step);
};
