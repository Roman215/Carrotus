#pragma once

#include "CommonRenderResources.h"
#include "CoreMinimal.h"
#include "GlobalShader.h"
#include "PipelineStateCache.h"
#include "RHIStaticStates.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "ShaderParameterStruct.h"

/** What every pass of a frame knows. */
BEGIN_SHADER_PARAMETER_STRUCT(FPassParameters, )
	SHADER_PARAMETER_TEXTURE(Texture2D<uint>, Sheet)
	SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, Colours)
	SHADER_PARAMETER(FIntPoint, Corner)
	SHADER_PARAMETER(FVector2f, PerTargetPixel)
	SHADER_PARAMETER(FIntPoint, DisplayPixels)
	RENDER_TARGET_BINDING_SLOTS()
END_SHADER_PARAMETER_STRUCT()

/** Something a frame is drawn into, and where in it the frame begins. */
struct FFrameTarget
{
	FRDGTextureRef Texture = nullptr;
	FIntPoint Corner = FIntPoint::ZeroValue;
	/** Where in its pixel of the game each pixel lies, and what of it shines; none where nobody asks. */
	FRDGTextureRef Places = nullptr;
	FRDGTextureRef Shine = nullptr;
};

/** Draws rectangles into the targets the parameters name. */
template <typename FVertexShader, typename FPixelShader, typename FParameters>
void AddPass(FRDGBuilder& GraphBuilder, FRDGEventName&& Name, FParameters* Parameters, FIntPoint Size, uint32 Instances,
	const typename FPixelShader::FPermutationDomain& Kind = {})
{
	const FGlobalShaderMap* const ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
	const TShaderMapRef<FVertexShader> VertexShader(ShaderMap);
	const TShaderMapRef<FPixelShader> PixelShader(ShaderMap, Kind);
	ClearUnusedGraphResources(VertexShader, PixelShader, Parameters);
	GraphBuilder.AddPass(MoveTemp(Name), Parameters, ERDGPassFlags::Raster,
		[Parameters, VertexShader, PixelShader, Size, Instances](FRDGAsyncTask, FRHICommandList& RHICmdList)
		{
			RHICmdList.SetViewport(0.0f, 0.0f, 0.0f, static_cast<float>(Size.X), static_cast<float>(Size.Y), 1.0f);
			RHICmdList.SetScissorRect(false, 0, 0, 0, 0);
			FGraphicsPipelineStateInitializer State;
			RHICmdList.ApplyCachedRenderTargets(State);
			// A colour comes with how much stays of what is below it, and so does what it shines. The target's own alpha stays whole. Between the
			// two stands the place in the game's pixel, which nothing mixes with.
			State.BlendState = TStaticBlendState<CW_RGB, BO_Add, BF_One, BF_SourceAlpha, BO_Add, BF_One, BF_Zero,
				CW_RGBA, BO_Add, BF_One, BF_Zero, BO_Add, BF_One, BF_Zero,
				CW_RGB, BO_Add, BF_One, BF_SourceAlpha>::GetRHI();
			State.RasterizerState = TStaticRasterizerState<FM_Solid, CM_None>::GetRHI();
			State.DepthStencilState = TStaticDepthStencilState<false, CF_Always>::GetRHI();
			State.BoundShaderState.VertexDeclarationRHI = GEmptyVertexDeclaration.VertexDeclarationRHI;
			State.BoundShaderState.VertexShaderRHI = VertexShader.GetVertexShader();
			State.BoundShaderState.PixelShaderRHI = PixelShader.GetPixelShader();
			State.PrimitiveType = PT_TriangleList;
			SetGraphicsPipelineState(RHICmdList, State, 0);
			SetShaderParameters(RHICmdList, VertexShader, VertexShader.GetVertexShader(), *Parameters);
			SetShaderParameters(RHICmdList, PixelShader, PixelShader.GetPixelShader(), *Parameters);
			RHICmdList.DrawPrimitive(0, 2, Instances);
		});
}
