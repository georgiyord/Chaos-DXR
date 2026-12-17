struct PSInput {
  float4 position : SV_POSITION;
  float3 worldPosition : TEXCOORD;
  float3 normal : NORMAL;
  float3 color : COLOR;
};

cbuffer RootConstants : register(b0) {
  int frameIdx;
  float2 cursorPos;
  int padding;
  float3 cameraTranslationCoords;
};

cbuffer ViewMatrixBuffer : register(b1) { float4x4 view_matrix; };

float4 main(PSInput inputPixel) : SV_TARGET {
  float4 redColor = float4(1.0, 0.0, 0.0, 1.0);
  float4 purpleColor = float4(1.0, 0.0, 1.0, 1.0);
  float3 cameraDirection = normalize(inputPixel.worldPosition -
                                     mul(view_matrix, float4(0, 0, 1, 1)).xyz);
  // float angleOfView = dot(cameraDirection, inputPixel.normal);
  float angleOfView = dot(float3(.5, .5, .5), inputPixel.normal);
  angleOfView = abs(angleOfView);

  float step = (frameIdx % 10000) / 5000.0;
  if (step > 1.0)
    step = 2 - step;

  // return lerp(redColor, purpleColor, step) * angleOfView;
  return float4(.8, .8, .8, 1) * angleOfView;
  // return float4(inputPixel.normal, 1);
};
