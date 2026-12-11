// Copyright (c) 2026 The Foundry Visionmongers Ltd. All Rights Reserved.

#include "gtest/gtest.h"

#include "pxr/pxr.h"
#include "pxr/usd/usd/stage.h"
#include "pxr/usd/usdShade/material.h"

#include "usdKatana/attrMap.h"
#include "usdKatana/readMaterial.h"
#include "usdKatana/usdInArgs.h"
#include "usdKatana/usdInPrivateData.h"

PXR_NAMESPACE_OPEN_SCOPE

namespace ReadMaterialTests
{
class ReadMaterialTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite() { _stage = UsdStage::Open("test/nodegraphMaterial.usda"); }

    static void TearDownTestSuite() { _stage.Reset(); }

    static FnAttribute::GroupAttribute readMaterial(const char* path)
    {
        const UsdShadeMaterial material = UsdShadeMaterial::Get(_stage, SdfPath(path));
        EXPECT_TRUE(static_cast<bool>(material));

        ArgsBuilder usdInArgsBuilder;
        usdInArgsBuilder.stage = _stage;
        usdInArgsBuilder.rootLocation = "/root";
        usdInArgsBuilder.isolatePath = "";
        usdInArgsBuilder.sessionLocation = "";
        auto usdInArgs = usdInArgsBuilder.build();

        const UsdKatanaUsdInPrivateData privateData(material.GetPrim(), usdInArgs);
        UsdKatanaAttrMap attrs;
        UsdKatanaReadMaterial(material, /*flatten=*/true, privateData, attrs);
        return attrs.build();
    }

    static UsdStageRefPtr _stage;
};
UsdStageRefPtr ReadMaterialTest::_stage;

// NodeGraphs are not written to material.nodes, so a terminal that is connected through a NodeGraph
// must name the shader behind it, otherwise NetworkMaterialEdit cannot find the node.
TEST_F(ReadMaterialTest, TerminalConnectedThroughNodeGraphRefersToShader)
{
    const FnAttribute::GroupAttribute result = readMaterial("/root/NodeGraphMaterial");

    const FnAttribute::StringAttribute terminal =
        result.getChildByName("material.terminals.usdSurface");
    ASSERT_TRUE(terminal.isValid());
    EXPECT_EQ(terminal.getValue("", false), "nodegraphusdpreviewsurface");

    const FnAttribute::StringAttribute terminalPort =
        result.getChildByName("material.terminals.usdSurfacePort");
    ASSERT_TRUE(terminalPort.isValid());
    EXPECT_EQ(terminalPort.getValue("", false), "surface");

    EXPECT_TRUE(
        result.getChildByName("material.nodes.nodegraphusdpreviewsurface.srcName").isValid());
    EXPECT_FALSE(result.getChildByName("material.nodes.nodegraph").isValid());
}

TEST_F(ReadMaterialTest, TerminalConnectedThroughNestedNodeGraphsRefersToShader)
{
    const FnAttribute::GroupAttribute result = readMaterial("/root/NestedNodeGraphMaterial");

    const FnAttribute::StringAttribute terminal =
        result.getChildByName("material.terminals.usdSurface");
    ASSERT_TRUE(terminal.isValid());
    EXPECT_EQ(terminal.getValue("", false), "outerinnershader");
    EXPECT_TRUE(result.getChildByName("material.nodes.outerinnershader.srcName").isValid());
}

TEST_F(ReadMaterialTest, TerminalConnectedToDanglingNodeGraphIsSkipped)
{
    const FnAttribute::GroupAttribute result = readMaterial("/root/DanglingNodeGraphMaterial");
    EXPECT_FALSE(result.getChildByName("material.terminals.usdSurface").isValid());
    EXPECT_FALSE(result.getChildByName("material.terminals.usdSurfacePort").isValid());
}
// An input promoted from a NodeGraph to the Material ends on the Material prim, which is not in
// material.nodes. It is exposed through material.interface instead, so no connection may name it.
TEST_F(ReadMaterialTest, ShaderInputPromotedThroughNodeGraphToMaterialHasNoConnection)
{
    const FnAttribute::GroupAttribute result = readMaterial("/root/PromotedInputNodeGraphMaterial");

    EXPECT_TRUE(
        result.getChildByName("material.nodes.nodegraphusdpreviewsurface.srcName").isValid());
    EXPECT_FALSE(
        result.getChildByName("material.nodes.nodegraphusdpreviewsurface.connections.roughness")
            .isValid());

    const FnAttribute::StringAttribute interfaceSrc =
        result.getChildByName("material.interface.roughness.src");
    ASSERT_TRUE(interfaceSrc.isValid());
    EXPECT_EQ(interfaceSrc.getValue("", false), "nodegraphusdpreviewsurface.roughness");
}
}  // namespace ReadMaterialTests

PXR_NAMESPACE_CLOSE_SCOPE
