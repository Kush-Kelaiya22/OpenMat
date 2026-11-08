% VECTOR_ROTATION.M - 2-D and 3-D Vector Rotation Demo in OpenMat
% Demonstrates SO(2) and SO(3) orthogonal rotation transformations,
% preservation of Euclidean norm and inner dot products, and visualization.

format short

disp('=== 1. 2-D Vector Rotation ===')
% Define 45-degree rotation in 2D
theta = pi / 4;
R2 = rot2d(theta)

v2 = [1; 0];
v2_rot = R2 * v2

% Verify length conservation: ||R * v|| == ||v||
len_orig = norm(v2)
len_rot = norm(v2_rot)

disp('=== 2. 3-D Coordinate Axis Rotations ===')
v3 = [1; 0; 0];

% Rotate 90 degrees about Z-axis
Rz = rotz(pi / 2)
v_z = Rz * v3

% Rotate 90 degrees about Y-axis
Ry = roty(pi / 2)
v_y = Ry * v3

% Rotate 45 degrees about X-axis
Rx = rotx(pi / 4)
v_x = Rx * [0; 1; 0]

disp('=== 3. Composite 3-D Rotation (Euler Angles) ===')
% Combined transformation: R = Rz * Ry * Rx
R_composite = Rz * Ry * Rx
v_test = [1; 2; 3];
v_final = R_composite * v_test

% Norm conservation check (must equal 0)
norm_diff = norm(v_final) - norm(v_test)

disp('=== 4. Inner Dot Product & Cross Product ===')
a = [1; 0; 0];
b = [0; 1; 0];

% Dot product before and after rotation
dot_orig = dot(a, b)
dot_rot = dot(R_composite * a, R_composite * b)

% Cross product (perpendicular vector)
c = cross(a, b)

disp('=== 5. 2-D Orbit Trajectory ===')
t = linspace(0, 2*pi, 100);
x = cos(t);
y = sin(t);
plot(x, y)

disp('Vector rotation demonstration complete.')
