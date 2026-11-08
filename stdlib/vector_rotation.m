% VECTOR_ROTATION.M - 2-D and 3-D Vector Rotation & Trajectory in OpenMat
% Demonstrates SO(2) and SO(3) orthogonal rotation transformations,
% norm and inner dot product preservation, physical vector line drawing,
% and continuous rotation trajectory visualization.

format short

disp('=== 1. 2-D Vector Rotation & Vector Lines ===')
% Initial 2-D vector along X-axis
v0 = [3.0; 0.0];
len0 = norm(v0)

% Intermediate rotations fanning through 60 degrees (pi/3 radians)
v15 = rot2d(pi / 12) * v0
v30 = rot2d(pi / 6) * v0
v45 = rot2d(pi / 4) * v0
v60 = rot2d(pi / 3) * v0

% Euclidean length invariance check: ||R * v|| == ||v||
len_diff_2d = norm(v60) - len0

disp('=== 2. Physically Plotting 2-D Vector Lines & Swept Arc (Figure 1) ===')
% Vector line segments from origin [0, 0] to each tip
x_v0  = [0, v0(1)];   y_v0  = [0, v0(2)];
x_v15 = [0, v15(1)];  y_v15 = [0, v15(2)];
x_v30 = [0, v30(1)];  y_v30 = [0, v30(2)];
x_v45 = [0, v45(1)];  y_v45 = [0, v45(2)];
x_v60 = [0, v60(1)];  y_v60 = [0, v60(2)];

% Swept circular trajectory arc showing the continuous physical rotation path
t_arc = linspace(0, pi / 3, 50);
arc_x = 3.0 * cos(t_arc);
arc_y = 3.0 * sin(t_arc);

hold on
plot(arc_x, arc_y);
plot(x_v0, y_v0);
plot(x_v15, y_v15);
plot(x_v30, y_v30);
plot(x_v45, y_v45);
plot(x_v60, y_v60);
hold off

disp('=== 3. 3-D Coordinate Rotations (SO(3)) ===')
u0 = [2.5; 0.0; 0.0];

% Rotate about Z-axis fanning across 90 degrees
u30 = rotz(pi / 6) * u0
u60 = rotz(pi / 3) * u0
u90 = rotz(pi / 2) * u0

% Inclined 3-D out-of-plane rotation (tilted 45 degrees up into Z-axis)
Rx = rotx(pi / 4)
u_tilted = Rx * u90

% Dot product and cross product invariances
a = [1; 0; 0];
b = [0; 1; 0];
dot_orig = dot(a, b)
R_test = rotz(pi / 3) * rotx(pi / 4);
dot_rot = dot(R_test * a, R_test * b)
c_perp = cross(a, b)

disp('=== 4. Physically Plotting 3-D Vector Lines & Swept Trajectory (Figure 2) ===')
% Swept circular arc in XY plane
t3 = linspace(0, pi / 2, 50);
arc3_x = 2.5 * cos(t3);
arc3_y = 2.5 * sin(t3);
arc3_z = zeros(1, 50);

% Swept arc rising out-of-plane from Y into Z
psi = linspace(0, pi / 4, 50);
arc_z_x = zeros(1, 50);
arc_z_y = 2.5 * cos(psi);
arc_z_z = 2.5 * sin(psi);

hold on
plot3(arc3_x, arc3_y, arc3_z);
plot3([0, u0(1)], [0, u0(2)], [0, u0(3)]);
plot3([0, u30(1)], [0, u30(2)], [0, u30(3)]);
plot3([0, u60(1)], [0, u60(2)], [0, u60(3)]);
plot3([0, u90(1)], [0, u90(2)], [0, u90(3)]);
plot3(arc_z_x, arc_z_y, arc_z_z);
plot3([0, u_tilted(1)], [0, u_tilted(2)], [0, u_tilted(3)]);
hold off

disp('Vector rotation demonstration and physical plotting complete.')
