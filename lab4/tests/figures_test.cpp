#include <gtest/gtest.h>
#include <sstream>
#include <cmath>
#include <numbers>

#include "../include/figures.h"

using Geometry::AbstractFigure;
using Geometry::Cube;
using Geometry::Sphere;
using Geometry::Cone;
using Geometry::FiguresCollection;

constexpr double EPSILON = 1e-6;

TEST(CubeTest, MetricCalculation) {
    Cube cube(3.0);
    EXPECT_NEAR(cube.metric(), 27.0, EPSILON);
}

TEST(SphereTest, MetricCalculation) {
    Sphere sphere(2.0);
    double expectedVolume = 4.0 * std::numbers::pi * 8.0 / 3.0;
    EXPECT_NEAR(sphere.metric(), expectedVolume, EPSILON);
}

TEST(ConeTest, MetricCalculation) {
    Cone cone(3.0, 4.0);
    double expectedVolume = std::numbers::pi * 9.0 * 4.0 / 3.0;
    EXPECT_NEAR(cone.metric(), expectedVolume, EPSILON);
}

TEST(TypeSpecificMethodsTest, CubeEdge) {
    Cube cube(5.0);
    EXPECT_NEAR(cube.getEdge(), 5.0, EPSILON);
}

TEST(TypeSpecificMethodsTest, SphereRadius) {
    Sphere sphere(4.5);
    EXPECT_NEAR(sphere.getRadius(), 4.5, EPSILON);
}

TEST(TypeSpecificMethodsTest, ConeSlantHeight) {
    Cone cone(3.0, 4.0);
    EXPECT_NEAR(cone.slantHeight(), 5.0, EPSILON);
}

TEST(BoundaryCasesTest, InvalidDimensionsThrow) {
    EXPECT_THROW(Cube(-1.0), std::invalid_argument);
    EXPECT_THROW(Cube(0.0), std::invalid_argument);

    EXPECT_THROW(Sphere(-5.0), std::invalid_argument);
    EXPECT_THROW(Sphere(0.0), std::invalid_argument);

    EXPECT_THROW(Cone(-3.0, 4.0), std::invalid_argument);
    EXPECT_THROW(Cone(3.0, -4.0), std::invalid_argument);
    EXPECT_THROW(Cone(0.0, 0.0), std::invalid_argument);
}

TEST(FitsInBoxTest, CubeFits) {
    Cube cube(2.0);
    EXPECT_TRUE(cube.fitsInBox(8.0));
    EXPECT_TRUE(cube.fitsInBox(27.0));
    EXPECT_FALSE(cube.fitsInBox(7.0));
}

TEST(FitsInBoxTest, SphereFits) {
    Sphere sphere(2.0);
    EXPECT_TRUE(sphere.fitsInBox(64.0));
    EXPECT_FALSE(sphere.fitsInBox(63.0));
}

TEST(FitsInBoxTest, ConeFits) {
    Cone cone(2.0, 5.0);
    EXPECT_TRUE(cone.fitsInBox(125.0));
    EXPECT_FALSE(cone.fitsInBox(64.0));
}

class FiguresCollectionTestFixture : public ::testing::Test {
protected:
    FiguresCollection collection;

    void TearDown() override {

    }
};

TEST_F(FiguresCollectionTestFixture, EmptyCollectionProperties) {
    EXPECT_EQ(collection.getSize(), 0U);
    EXPECT_TRUE(collection.isEmpty());
}

TEST_F(FiguresCollectionTestFixture, AddObjects) {
    collection.pushBack(new Cube(2.0));
    collection.pushBack(new Sphere(3.0));
    
    EXPECT_EQ(collection.getSize(), 2U);
    EXPECT_FALSE(collection.isEmpty());
}

TEST_F(FiguresCollectionTestFixture, HandlesNullptrAddition) {
    EXPECT_FALSE(collection.pushBack(nullptr));
    EXPECT_EQ(collection.getSize(), 0U);
}

TEST_F(FiguresCollectionTestFixture, DynamicCastCorrectType) {
    collection.pushBack(new Cube(3.0));
    collection.pushBack(new Sphere(2.0));

    auto* cubePtr = dynamic_cast<Cube*>(collection[0]);
    EXPECT_NE(cubePtr, nullptr);
    if (cubePtr) {
        EXPECT_NEAR(cubePtr->getEdge(), 3.0, EPSILON);
    }

    auto* falseSpherePtr = dynamic_cast<Sphere*>(collection[0]);
    EXPECT_EQ(falseSpherePtr, nullptr);
}

TEST(ComparisonOperatorsTest, EqualityByMetric) {
    Cube cube(2.0);
    
    double radius = std::cbrt(8.0 * 3.0 / (4.0 * std::numbers::pi));
    Sphere sphereWithSameVolume(radius);

    EXPECT_TRUE(cube == sphereWithSameVolume);

    Sphere differentSphere(5.0);
    EXPECT_FALSE(cube == differentSphere);
}

TEST(ConversionOperatorTest, CastToDoubleReturnsMetric) {
    Cube cube(3.0);
    double volume = static_cast<double>(cube);
    EXPECT_NEAR(volume, 27.0, EPSILON);
}

TEST(StreamIOFormattingTest, PrintOutputFormat) {
    Cube cube(4.0);
    std::ostringstream oss;
    oss << cube;
    std::string output = oss.str();
    
    EXPECT_NE(output.find("Cube:"), std::string::npos);
    EXPECT_NE(output.find("edge = 4"), std::string::npos);
    EXPECT_NE(output.find("volume = 64"), std::string::npos);
}

TEST(StreamIOFormattingTest, ReadInputRawNumbers) {
    std::istringstream iss("3.0");
    Cube cube;
    iss >> cube;
    
    EXPECT_NEAR(cube.getEdge(), 3.0, EPSILON);
    EXPECT_NEAR(cube.metric(), 27.0, EPSILON);
}