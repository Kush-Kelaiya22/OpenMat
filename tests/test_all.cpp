#include <gtest/gtest.h>
#include "openmat/types.hpp"
#include "openmat/buffer.hpp"
#include "openmat/array.hpp"
#include "openmat/value.hpp"
#include "openmat/session.hpp"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

using namespace openmat;

TEST(OpenMatCore, Version) {
  EXPECT_FALSE(version().empty());
  EXPECT_EQ(version(), "1.0.0");
  EXPECT_EQ(VERSION_MAJOR, 1);
  EXPECT_EQ(VERSION_MINOR, 0);
  EXPECT_EQ(VERSION_PATCH, 0);
}

TEST(OpenMatDims, BasicDimensions) {
  Dims d1(3, 4);
  EXPECT_EQ(d1.rows(), 3);
  EXPECT_EQ(d1.cols(), 4);
  EXPECT_EQ(d1.numel(), 12);
  EXPECT_EQ(d1.toString(), "3x4");
  EXPECT_TRUE(d1.isMatrix());
  EXPECT_FALSE(d1.isVector());
  EXPECT_FALSE(d1.isScalar());

  // Trailing singletons trimmed past 2D
  Dims d2({2, 3, 1, 1});
  EXPECT_EQ(d2.ndims(), 2);
  EXPECT_EQ(d2.rows(), 2);
  EXPECT_EQ(d2.cols(), 3);

  // Scalar is 1x1
  Dims dScalar(1, 1);
  EXPECT_TRUE(dScalar.isScalar());
  EXPECT_EQ(dScalar.numel(), 1);
}

TEST(OpenMatDims, SubscriptAndLinearIndexing) {
  Dims d(3, 4);
  // Column-major: index = row + col * rows
  EXPECT_EQ(d.subToInd({0, 0}), 0);
  EXPECT_EQ(d.subToInd({1, 0}), 1);
  EXPECT_EQ(d.subToInd({2, 0}), 2);
  EXPECT_EQ(d.subToInd({0, 1}), 3);
  EXPECT_EQ(d.subToInd({2, 3}), 11);

  auto subs = d.indToSub(11);
  ASSERT_EQ(subs.size(), 2);
  EXPECT_EQ(subs[0], 2);
  EXPECT_EQ(subs[1], 3);
}

TEST(OpenMatBuffer, AllocateAndClone) {
  Buffer buf(64);
  EXPECT_EQ(buf.sizeBytes(), 64);
  EXPECT_NE(buf.data(), nullptr);

  auto cloneBuf = buf.clone();
  EXPECT_EQ(cloneBuf->sizeBytes(), 64);
  EXPECT_NE(cloneBuf->data(), buf.data());
}

TEST(OpenMatArray, ZerosOnesEye) {
  Array z = Array::zeros(Dims(2, 3));
  EXPECT_EQ(z.rows(), 2);
  EXPECT_EQ(z.cols(), 3);
  EXPECT_EQ(z.numel(), 6);
  for (size_t i = 0; i < z.numel(); ++i) {
    EXPECT_DOUBLE_EQ(z.getScalar(i), 0.0);
  }

  Array o = Array::ones(Dims(3, 2));
  for (size_t i = 0; i < o.numel(); ++i) {
    EXPECT_DOUBLE_EQ(o.getScalar(i), 1.0);
  }

  Array eye3 = Array::eye(3);
  EXPECT_EQ(eye3.rows(), 3);
  EXPECT_EQ(eye3.cols(), 3);
  for (size_t r = 0; r < 3; ++r) {
    for (size_t c = 0; c < 3; ++c) {
      EXPECT_DOUBLE_EQ(eye3.get(r, c), (r == c ? 1.0 : 0.0));
    }
  }
}

TEST(OpenMatArray, LinspaceAndColon) {
  Array ls = Array::linspace(0, 10, 5);
  EXPECT_EQ(ls.numel(), 5);
  EXPECT_DOUBLE_EQ(ls.getScalar(0), 0.0);
  EXPECT_DOUBLE_EQ(ls.getScalar(1), 2.5);
  EXPECT_DOUBLE_EQ(ls.getScalar(2), 5.0);
  EXPECT_DOUBLE_EQ(ls.getScalar(3), 7.5);
  EXPECT_DOUBLE_EQ(ls.getScalar(4), 10.0);

  Array cl = Array::colon(1, 2, 7); // [1, 3, 5, 7]
  EXPECT_EQ(cl.numel(), 4);
  EXPECT_DOUBLE_EQ(cl.getScalar(0), 1.0);
  EXPECT_DOUBLE_EQ(cl.getScalar(1), 3.0);
  EXPECT_DOUBLE_EQ(cl.getScalar(2), 5.0);
  EXPECT_DOUBLE_EQ(cl.getScalar(3), 7.0);
}

TEST(OpenMatArray, TransposeAndCopyOnWrite) {
  Array a(Dims(2, 3));
  a.set(0, 0, 1); a.set(0, 1, 2); a.set(0, 2, 3);
  a.set(1, 0, 4); a.set(1, 1, 5); a.set(1, 2, 6);

  Array at = a.transpose();
  EXPECT_EQ(at.rows(), 3);
  EXPECT_EQ(at.cols(), 2);
  EXPECT_DOUBLE_EQ(at.get(0, 0), 1);
  EXPECT_DOUBLE_EQ(at.get(1, 0), 2);
  EXPECT_DOUBLE_EQ(at.get(2, 0), 3);
  EXPECT_DOUBLE_EQ(at.get(0, 1), 4);
  EXPECT_DOUBLE_EQ(at.get(1, 1), 5);
  EXPECT_DOUBLE_EQ(at.get(2, 1), 6);

  // COW test
  Array b = a; // shallow copy shares buffer
  b.set(0, 0, 999.0); // should detach and not affect 'a'
  EXPECT_DOUBLE_EQ(b.get(0, 0), 999.0);
  EXPECT_DOUBLE_EQ(a.get(0, 0), 1.0);
}

TEST(OpenMatValue, LinearAlgebra) {
  // A = [4, 1; 2, 3]
  Array arrA(Dims(2, 2));
  arrA.set(0, 0, 4); arrA.set(0, 1, 1);
  arrA.set(1, 0, 2); arrA.set(1, 1, 3);
  Value A(arrA);

  // det(A) = 4*3 - 1*2 = 10
  EXPECT_NEAR(Value::det(A), 10.0, 1e-9);

  // rank(A) = 2
  EXPECT_EQ(Value::rank(A), 2);

  // inv(A) * A == I
  Value invA = Value::inv(A);
  Value identity = Value::mtimes(invA, A);
  EXPECT_NEAR(identity.asArray().get(0, 0), 1.0, 1e-9);
  EXPECT_NEAR(identity.asArray().get(0, 1), 0.0, 1e-9);
  EXPECT_NEAR(identity.asArray().get(1, 0), 0.0, 1e-9);
  EXPECT_NEAR(identity.asArray().get(1, 1), 1.0, 1e-9);

  // Solve A \ b
  Array arrB(Dims(2, 1));
  arrB.set(0, 0, 10);
  arrB.set(1, 0, 10);
  Value b(arrB);

  Value x = Value::solve(A, b);
  // Verify A * x == b
  Value Ax = Value::mtimes(A, x);
  EXPECT_NEAR(Ax.asArray().get(0, 0), 10.0, 1e-9);
  EXPECT_NEAR(Ax.asArray().get(1, 0), 10.0, 1e-9);
}

TEST(OpenMatSession, ExecutionAndWorkspace) {
  Session s;

  // Scalar arithmetic
  auto r1 = s.eval("x = 5 + 3 * 2;");
  EXPECT_TRUE(r1.ok);
  EXPECT_TRUE(s.hasVariable("x"));
  EXPECT_DOUBLE_EQ(s.getVariable("x").toDouble(), 11.0);

  // Matrix creation
  auto r2 = s.eval("M = [1, 2; 3, 4]");
  EXPECT_TRUE(r2.ok);
  EXPECT_TRUE(s.hasVariable("M"));
  Value M = s.getVariable("M");
  EXPECT_EQ(M.dims().rows(), 2);
  EXPECT_EQ(M.dims().cols(), 2);
  EXPECT_DOUBLE_EQ(M.asArray().get(0, 0), 1.0);
  EXPECT_DOUBLE_EQ(M.asArray().get(0, 1), 2.0);
  EXPECT_DOUBLE_EQ(M.asArray().get(1, 0), 3.0);
  EXPECT_DOUBLE_EQ(M.asArray().get(1, 1), 4.0);

  // Matrix operations
  auto r3 = s.eval("d = det(M)");
  EXPECT_TRUE(r3.ok);
  EXPECT_NEAR(s.getVariable("d").toDouble(), -2.0, 1e-9);

  // Default ans
  auto r4 = s.eval("100 * 2");
  EXPECT_TRUE(r4.ok);
  EXPECT_TRUE(s.hasVariable("ans"));
  EXPECT_DOUBLE_EQ(s.getVariable("ans").toDouble(), 200.0);

  // whos table
  auto vars = s.getWorkspaceVariables();
  EXPECT_GE(vars.size(), 4); // pi, eps, x, M, d, ans
}

TEST(OpenMatSession, VectorOperationsAndRotations) {
  Session s;

  // Dot product
  auto rDot = s.eval("d = dot([1, 2, 3], [4, 5, 6]);");
  EXPECT_TRUE(rDot.ok);
  EXPECT_NEAR(s.getVariable("d").toDouble(), 32.0, 1e-9);

  // Cross product
  auto rCross = s.eval("c = cross([1, 0, 0], [0, 1, 0]);");
  EXPECT_TRUE(rCross.ok);
  Value c = s.getVariable("c");
  EXPECT_NEAR(c.asArray().getScalar(0), 0.0, 1e-9);
  EXPECT_NEAR(c.asArray().getScalar(1), 0.0, 1e-9);
  EXPECT_NEAR(c.asArray().getScalar(2), 1.0, 1e-9);

  // Euclidean norm
  auto rNorm = s.eval("n = norm([3, 4]);");
  EXPECT_TRUE(rNorm.ok);
  EXPECT_NEAR(s.getVariable("n").toDouble(), 5.0, 1e-9);

  // 2D Rotation matrix: rot2d(pi/2) -> [[0, -1], [1, 0]]
  auto rRot2d = s.eval("R2 = rot2d(pi / 2);");
  EXPECT_TRUE(rRot2d.ok);
  Value R2 = s.getVariable("R2");
  EXPECT_EQ(R2.dims().rows(), 2);
  EXPECT_EQ(R2.dims().cols(), 2);
  EXPECT_NEAR(R2.asArray().get(0, 0), 0.0, 1e-9);
  EXPECT_NEAR(R2.asArray().get(0, 1), -1.0, 1e-9);
  EXPECT_NEAR(R2.asArray().get(1, 0), 1.0, 1e-9);
  EXPECT_NEAR(R2.asArray().get(1, 1), 0.0, 1e-9);

  // 3D Rotations: rotz(pi)
  auto rRotz = s.eval("Rz = rotz(pi);");
  EXPECT_TRUE(rRotz.ok);
  Value Rz = s.getVariable("Rz");
  EXPECT_EQ(Rz.dims().rows(), 3);
  EXPECT_EQ(Rz.dims().cols(), 3);
  EXPECT_NEAR(Rz.asArray().get(0, 0), -1.0, 1e-9);
  EXPECT_NEAR(Rz.asArray().get(1, 1), -1.0, 1e-9);
  EXPECT_NEAR(Rz.asArray().get(2, 2), 1.0, 1e-9);
}

TEST(OpenMatSession, VectorRotationScriptExecutionAndPlotting) {
  Session s;

  int series2DCount = 0;
  int curves3DCount = 0;
  s.setPlot2DCallback([&series2DCount](const std::string&, const std::vector<double>& x, const std::vector<double>& y) {
    EXPECT_FALSE(x.empty());
    EXPECT_FALSE(y.empty());
    series2DCount++;
  });
  s.setPlot3DCurveCallback([&curves3DCount](const std::string&, const std::vector<double>& x, const std::vector<double>& y, const std::vector<double>& z) {
    EXPECT_FALSE(x.empty());
    EXPECT_FALSE(y.empty());
    EXPECT_FALSE(z.empty());
    curves3DCount++;
  });

  // Execute vector_rotation.m script via run('vector_rotation.m')
  auto res = s.eval("run('vector_rotation.m')");
  EXPECT_TRUE(res.ok) << res.output;

  // Verify SO(2) and SO(3) transformed vectors and invariances
  EXPECT_TRUE(s.hasVariable("v60"));
  s.eval("nv60 = norm(v60); nu90 = norm(u90); nuTilted = norm(u_tilted);");
  EXPECT_NEAR(s.getVariable("nv60").toDouble(), 3.0, 1e-6);

  EXPECT_TRUE(s.hasVariable("u90"));
  EXPECT_NEAR(s.getVariable("nu90").toDouble(), 2.5, 1e-6);

  EXPECT_TRUE(s.hasVariable("u_tilted"));
  EXPECT_NEAR(s.getVariable("nuTilted").toDouble(), 2.5, 1e-6);

  EXPECT_TRUE(s.hasVariable("dot_orig"));
  EXPECT_NEAR(s.getVariable("dot_orig").toDouble(), 0.0, 1e-6);

  EXPECT_TRUE(s.hasVariable("c_perp"));
  EXPECT_NEAR(s.getVariable("c_perp").asArray().getScalar(2), 1.0, 1e-6);

  // Verify that all 2D and 3D physical vector lines and swept arcs were plotted
  EXPECT_EQ(series2DCount, 6); // 1 swept arc + 5 physical vector lines
  EXPECT_EQ(curves3DCount, 7); // 1 XY arc + 4 vector lines + 1 rising arc + 1 tilted line
}

TEST(OpenMatSession, FormatPrecisionAndHelp) {
  Session s;

  // Help command
  auto rHelp = s.eval("help");
  EXPECT_TRUE(rHelp.ok);
  EXPECT_NE(rHelp.output.find("OpenMat Help System"), std::string::npos);
  EXPECT_NE(rHelp.output.find("rot2d"), std::string::npos);

  auto rHelpPlot = s.eval("help plot");
  EXPECT_TRUE(rHelpPlot.ok);
  EXPECT_NE(rHelpPlot.output.find("Linear 2-D plot"), std::string::npos);

  // Precision switching
  EXPECT_EQ(s.getFormatPrecision(), FormatPrecision::Short);
  s.eval("format long");
  EXPECT_EQ(s.getFormatPrecision(), FormatPrecision::Long);
  auto rPiLong = s.eval("pi");
  EXPECT_NE(rPiLong.output.find("3.141592653589793"), std::string::npos);

  s.eval("format short");
  EXPECT_EQ(s.getFormatPrecision(), FormatPrecision::Short);
  auto rPiShort = s.eval("pi");
  EXPECT_NE(rPiShort.output.find("3.1416"), std::string::npos);
}

TEST(OpenMatSession, PlotRetentionAndHold) {
  Session s;
  EXPECT_FALSE(s.isHoldOn());

  int clearCount2D = 0;
  int clearCount3D = 0;
  s.setPlotClearCallback([&](bool is3D) {
    if (is3D) clearCount3D++;
    else clearCount2D++;
  });

  int plot2dCount = 0;
  s.setPlot2DCallback([&](const std::string&, const std::vector<double>&, const std::vector<double>&) {
    plot2dCount++;
  });

  // 1. Initial plot with hold off: should trigger clear callback
  s.eval("plot([1, 2, 3], [4, 5, 6]);");
  EXPECT_EQ(clearCount2D, 1);
  EXPECT_EQ(plot2dCount, 1);

  // 2. Turn hold on via command
  auto rHoldOn = s.eval("hold on");
  EXPECT_TRUE(rHoldOn.ok);
  EXPECT_TRUE(s.isHoldOn());

  // Plot with hold on: should NOT trigger clear callback
  s.eval("plot([1, 2, 3], [7, 8, 9]);");
  EXPECT_EQ(clearCount2D, 1); // Not incremented!
  EXPECT_EQ(plot2dCount, 2);

  // 3. Toggle hold via 'hold'
  auto rHoldToggle = s.eval("hold");
  EXPECT_TRUE(rHoldToggle.ok);
  EXPECT_FALSE(s.isHoldOn());

  // Plot with hold off again: should trigger clear callback
  s.eval("plot([1, 2, 3], [10, 11, 12]);");
  EXPECT_EQ(clearCount2D, 2);
  EXPECT_EQ(plot2dCount, 3);

  // 4. Test 3D clear callback with 'peaks'
  int plot3dCount = 0;
  s.setPlot3DCallback([&](const std::string&, size_t, size_t, const std::vector<double>&) {
    plot3dCount++;
  });

  s.eval("peaks;");
  EXPECT_EQ(clearCount3D, 1);
  EXPECT_EQ(plot3dCount, 1);

  s.eval("hold on");
  s.eval("peaks;");
  EXPECT_EQ(clearCount3D, 1); // Not cleared when hold is on
  EXPECT_EQ(plot3dCount, 2);
}

TEST(OpenMatBackend, DynamicGpuAndOffload) {
  EXPECT_FALSE(backend::getDeviceDescription().empty());

  // Auto-GPU predicates
  backend::setAutoGpuEnabled(true);
  EXPECT_TRUE(backend::isAutoGpuEnabled());

  // Below threshold
  EXPECT_FALSE(backend::shouldOffloadToGpu(100));

  // If dGPU or CUDA is available, threshold triggers offload
  if (backend::isDgpuAvailable() || backend::isCudaAvailable()) {
    EXPECT_TRUE(backend::shouldOffloadToGpu(100000));
  } else {
    EXPECT_FALSE(backend::shouldOffloadToGpu(100000));
  }
}

TEST(OpenMatBackend, DgpuDetectionAndCpuFallback) {
  auto dev = backend::getDeviceInfo();
  EXPECT_FALSE(dev.deviceName.empty());

  // If dGPU is present (e.g. host RTX 4070 Laptop GPU), verify class and VRAM
  if (backend::isDgpuAvailable()) {
    EXPECT_TRUE(dev.isDiscrete);
    EXPECT_EQ(dev.gpuClassStr, "dGPU");
    EXPECT_GE(dev.totalMemoryBytes, 512ULL * 1024ULL * 1024ULL);
  }

  // Verify CPU fallback behavior when auto-GPU is disabled
  backend::setAutoGpuEnabled(false);
  EXPECT_FALSE(backend::isAutoGpuEnabled());
  EXPECT_FALSE(backend::shouldOffloadToGpu(1000000));
  backend::setAutoGpuEnabled(true);
  EXPECT_TRUE(backend::isAutoGpuEnabled());

  // Verify gpuDevice command output in session
  Session s;
  auto res = s.eval("gpuDevice");
  EXPECT_TRUE(res.ok);
  EXPECT_FALSE(res.output.empty());
  if (dev.isDiscrete) {
    EXPECT_NE(res.output.find("dGPU"), std::string::npos);
  } else {
    EXPECT_NE(res.output.find("CPU"), std::string::npos);
  }
}

TEST(OpenMatSession, SaveasHelpAndSyntax) {
  Session s;
  auto res = s.eval("help saveas");
  EXPECT_TRUE(res.ok);
  EXPECT_NE(res.output.find("SAVEAS"), std::string::npos);
  EXPECT_NE(res.output.find("PNG"), std::string::npos);
  EXPECT_NE(res.output.find("MP4"), std::string::npos);

  auto resExp = s.eval("help exportgraphics");
  EXPECT_TRUE(resExp.ok);
  EXPECT_NE(resExp.output.find("EXPORTGRAPHICS"), std::string::npos);
}

TEST(OpenMatSession, ComprehensiveHelpAndQuerySearch) {
  Session s;

  // 1. Directory listing when calling 'help'
  auto dirRes = s.eval("help");
  EXPECT_TRUE(dirRes.ok);
  EXPECT_NE(dirRes.output.find("Available Functions & Commands:"), std::string::npos);
  EXPECT_NE(dirRes.output.find("2D & 3D Visualization"), std::string::npos);
  EXPECT_NE(dirRes.output.find("Linear Algebra & Solvers"), std::string::npos);
  EXPECT_NE(dirRes.output.find("plot(Y)"), std::string::npos);
  EXPECT_NE(dirRes.output.find("inv(A)"), std::string::npos);

  // 2. Specific function with parameters: help <plot> and help plot
  auto plotRes = s.eval("help <plot>");
  EXPECT_TRUE(plotRes.ok);
  EXPECT_NE(plotRes.output.find("PLOT - Linear 2-D plot"), std::string::npos);
  EXPECT_NE(plotRes.output.find("Usage & Syntax:"), std::string::npos);
  EXPECT_NE(plotRes.output.find("Parameters & Arguments:"), std::string::npos);
  EXPECT_NE(plotRes.output.find("Mouse Wheel"), std::string::npos);

  // 3. Dual syntax with function and query: help <plot, video>
  auto queryRes = s.eval("help <plot, video>");
  EXPECT_TRUE(queryRes.ok);
  EXPECT_NE(queryRes.output.find("PLOT - Linear 2-D plot"), std::string::npos);
  EXPECT_NE(queryRes.output.find("[Query Match for 'video':]"), std::string::npos);
  EXPECT_NE(queryRes.output.find("saveas"), std::string::npos);

  // 4. Dual syntax with linear solver: help <inv, linear>
  auto invRes = s.eval("help <inv, linear>");
  EXPECT_TRUE(invRes.ok);
  EXPECT_NE(invRes.output.find("INV - Matrix inverse"), std::string::npos);
  EXPECT_NE(invRes.output.find("Parameters & Arguments:"), std::string::npos);
  EXPECT_NE(invRes.output.find("[Query Match for 'linear':]"), std::string::npos);

  // 5. Keyword search: help random (finds rand and randn)
  auto randRes = s.eval("help random");
  EXPECT_TRUE(randRes.ok);
  EXPECT_NE(randRes.output.find("Search Results for 'random'"), std::string::npos);
  EXPECT_NE(randRes.output.find("rand"), std::string::npos);
  EXPECT_NE(randRes.output.find("randn"), std::string::npos);

  // 6. Function syntax: help(sin)
  auto sinRes = s.eval("help(sin)");
  EXPECT_TRUE(sinRes.ok);
  EXPECT_NE(sinRes.output.find("SIN - Sine of argument in radians"), std::string::npos);
  EXPECT_NE(sinRes.output.find("Y = sin(X)"), std::string::npos);
}

TEST(OpenMatSession, StoredEquationsAndFplot) {
  Session s;

  size_t got2dPoints = 0;
  size_t got3dRows = 0, got3dCols = 0;
  s.setPlot2DCallback([&](const std::string&, const std::vector<double>& x, const std::vector<double>& y) {
    got2dPoints = std::min(x.size(), y.size());
  });
  s.setPlot3DCallback([&](const std::string&, size_t r, size_t c, const std::vector<double>& z) {
    got3dRows = r;
    got3dCols = c;
    EXPECT_EQ(z.size(), r * c);
  });

  // Define 1-variable anonymous equation
  auto r1 = s.eval("f = @(x) sin(x) + 0.5*x.^2;");
  EXPECT_TRUE(r1.ok) << r1.output;
  EXPECT_TRUE(s.hasEquation("f"));

  // Evaluate scalar & vector
  EXPECT_TRUE(s.eval("y0 = f(0);").ok);
  EXPECT_NEAR(s.getVariable("y0").toDouble(), 0.0, 1e-12);
  EXPECT_TRUE(s.eval("yv = f([0, pi/2]);").ok);
  EXPECT_EQ(s.getVariable("yv").numel(), 2u);
  EXPECT_NEAR(s.getVariable("yv").asArray().getScalar(1), 1.0 + 0.5 * (3.14159265358979323846 * 0.5) * (3.14159265358979323846 * 0.5), 1e-9);

  // fplot
  auto rfp = s.eval("fplot(f, [-pi, pi]);");
  EXPECT_TRUE(rfp.ok) << rfp.output;
  EXPECT_EQ(got2dPoints, 400u);

  // Define 2-variable shorthand equation and fsurf
  auto r2 = s.eval("g(x, y) = x.^2 + y.^2;");
  EXPECT_TRUE(r2.ok) << r2.output;
  EXPECT_TRUE(s.hasEquation("g"));
  EXPECT_TRUE(s.eval("z34 = g(3, 4);").ok);
  EXPECT_NEAR(s.getVariable("z34").toDouble(), 25.0, 1e-12);

  auto rfs = s.eval("fsurf(g, [-2, 2, -2, 2]);");
  EXPECT_TRUE(rfs.ok) << rfs.output;
  EXPECT_EQ(got3dRows, 45u);
  EXPECT_EQ(got3dCols, 45u);
}

TEST(OpenMatSession, SaveAndLoadWorkspaceWithEquations) {
  const std::string tmpFile = "test_ws_eq.omat";
  std::remove(tmpFile.c_str());

  {
    Session s1;
    EXPECT_TRUE(s1.eval("alpha = 42.125;").ok);
    EXPECT_TRUE(s1.eval("M = [1, 2; 3, 4];").ok);
    EXPECT_TRUE(s1.eval("label = 'OpenMat Test';").ok);
    EXPECT_TRUE(s1.eval("f = @(x) 2*x + 1;").ok);
    EXPECT_TRUE(s1.eval("g = @(x, y) x.^2 + y.^2;").ok);
    auto rSave = s1.eval("save('" + tmpFile + "');");
    EXPECT_TRUE(rSave.ok) << rSave.output;
  }

  {
    Session s2;
    auto rLoad = s2.eval("load('" + tmpFile + "');");
    EXPECT_TRUE(rLoad.ok) << rLoad.output;

    EXPECT_TRUE(s2.hasVariable("alpha"));
    EXPECT_NEAR(s2.getVariable("alpha").toDouble(), 42.125, 1e-12);

    EXPECT_TRUE(s2.hasVariable("M"));
    Value M = s2.getVariable("M");
    EXPECT_EQ(M.dims().rows(), 2u);
    EXPECT_EQ(M.dims().cols(), 2u);
    EXPECT_NEAR(M.asArray().get(1, 0), 3.0, 1e-12);

    EXPECT_TRUE(s2.hasVariable("label"));
    EXPECT_EQ(s2.getVariable("label").classId(), ClassID::Char);

    EXPECT_TRUE(s2.hasEquation("f"));
    EXPECT_TRUE(s2.hasEquation("g"));
    EXPECT_TRUE(s2.eval("res = g(3, 4);").ok);
    EXPECT_NEAR(s2.getVariable("res").toDouble(), 25.0, 1e-12);
  }

  std::remove(tmpFile.c_str());
}

TEST(OpenMatSession, PlotMetadataCommands) {
  Session s;
  std::vector<std::pair<std::string, std::string>> events;
  s.setPlotMetaCallback([&](const std::string& k, const std::string& v) {
    events.push_back({k, v});
  });

  EXPECT_TRUE(s.eval("title('Wave'); xlabel('Time (s)'); ylabel('Amp'); grid off; axis equal;").ok);
  ASSERT_EQ(events.size(), 5u);
  EXPECT_EQ(events[0].first, "title");
  EXPECT_EQ(events[0].second, "Wave");
  EXPECT_EQ(events[1].first, "xlabel");
  EXPECT_EQ(events[1].second, "Time (s)");
  EXPECT_EQ(events[2].first, "ylabel");
  EXPECT_EQ(events[2].second, "Amp");
  EXPECT_EQ(events[3].first, "grid");
  EXPECT_EQ(events[3].second, "off");
  EXPECT_EQ(events[4].first, "axis");
  EXPECT_EQ(events[4].second, "equal");
}

TEST(OpenMatSession, RegexFunctionsAndCatalogSearch) {
  Session s;

  auto r1 = s.eval("idx = regexp('OpenMat 2026 v2', '[0-9]+');");
  EXPECT_TRUE(r1.ok) << r1.output;
  Value idx = s.getVariable("idx");
  ASSERT_EQ(idx.numel(), 2u);
  EXPECT_DOUBLE_EQ(idx.asArray().getScalar(0), 9.0);
  EXPECT_DOUBLE_EQ(idx.asArray().getScalar(1), 15.0);

  auto r2 = s.eval("idx2 = regexpi('OpenMat', 'mat');");
  EXPECT_TRUE(r2.ok) << r2.output;
  EXPECT_DOUBLE_EQ(s.getVariable("idx2").toDouble(), 5.0);

  auto r3 = s.eval("rep = regexprep('a1 b2 c3', '[0-9]+', '#');");
  EXPECT_TRUE(r3.ok) << r3.output;
  EXPECT_EQ(s.getVariable("rep").classId(), ClassID::Char);

  auto catMatches = Session::searchHelpRegex("^reg.*");
  EXPECT_GE(catMatches.size(), 3u);
}

TEST(OpenMatSession, VectorMultiplicationAndMatlabFunctions) {
  Session s;

  // Inner product (1x3 * 3x1) and outer product (3x1 * 1x2)
  EXPECT_TRUE(s.eval("u = [1; 2; 3]; v = [4, 5]; O = u * v;").ok);
  Value O = s.getVariable("O");
  EXPECT_EQ(O.dims().rows(), 3u);
  EXPECT_EQ(O.dims().cols(), 2u);
  EXPECT_DOUBLE_EQ(O.asArray().get(2, 1), 15.0);

  // Implicit expansion: [1; 2] .* [10, 20] -> 2x2
  EXPECT_TRUE(s.eval("B = [1; 2] .* [10, 20];").ok);
  Value B = s.getVariable("B");
  EXPECT_EQ(B.dims().rows(), 2u);
  EXPECT_EQ(B.dims().cols(), 2u);
  EXPECT_DOUBLE_EQ(B.asArray().get(1, 1), 40.0);

  // outer, kron, diag, trace, eig, svd, std, median, sort, strcmp
  EXPECT_TRUE(s.eval("K = kron(eye(2), [1, 2; 3, 4]); tr = trace(K);").ok);
  EXPECT_DOUBLE_EQ(s.getVariable("tr").toDouble(), 10.0);

  EXPECT_TRUE(s.eval("ev = eig([2, 1; 1, 2]); sv = svd([3, 0; 0, 4]);").ok);
  EXPECT_EQ(s.getVariable("ev").numel(), 2u);
  EXPECT_NEAR(s.getVariable("sv").asArray().getScalar(0), 4.0, 1e-9);

  EXPECT_TRUE(s.eval("med = median([5, 1, 9, 3]); sd = std([2, 4, 4, 4, 5, 5, 7, 9]);").ok);
  EXPECT_DOUBLE_EQ(s.getVariable("med").toDouble(), 4.0);
  EXPECT_NEAR(s.getVariable("sd").toDouble(), 2.138089935299395, 1e-6);

  EXPECT_TRUE(s.eval("eqStr = strcmp(upper('abc'), 'ABC');").ok);
  EXPECT_DOUBLE_EQ(s.getVariable("eqStr").toDouble(), 1.0);
}

TEST(OpenMatBackend, ParallelMatMulAndElementwise) {
  const size_t N = 64;
  std::vector<double> A(N * N, 1.0), B(N * N, 2.0), C(N * N, 0.0);
  EXPECT_TRUE(backend::parallelMatMul(A.data(), B.data(), C.data(), N, N, N));
  EXPECT_NEAR(C[0], static_cast<double>(N) * 2.0, 1e-9);
  EXPECT_NEAR(C[N * N - 1], static_cast<double>(N) * 2.0, 1e-9);

  std::vector<double> E(100, 0.0);
  EXPECT_TRUE(backend::parallelElementwiseMul(A.data(), B.data(), E.data(), 100));
  EXPECT_DOUBLE_EQ(E[50], 2.0);

  double dp = backend::parallelDot(A.data(), B.data(), 100);
  EXPECT_DOUBLE_EQ(dp, 200.0);
}

TEST(OpenMatSession, FunctionHelpParamMetadata) {
  HelpSummary ls;
  EXPECT_TRUE(Session::getFunctionHelp("linspace", ls));
  EXPECT_EQ(ls.name, "linspace");
  ASSERT_GE(ls.params.size(), 2u);
  EXPECT_EQ(ls.params[1].name, "N");
  EXPECT_EQ(ls.params[1].type, "int");
  EXPECT_EQ(ls.params[1].defaultVal, "100");

  HelpSummary pl;
  EXPECT_TRUE(Session::getFunctionHelp("PLOT", pl));
  EXPECT_EQ(pl.name, "plot");
  EXPECT_FALSE(pl.params.empty());
}



