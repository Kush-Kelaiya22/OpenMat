% OpenMat Numerical Computing Demo
% Demonstrates MATLAB compatibility in C++20 with Eigen and CUDA

disp('=== OpenMat Demo Script ===')

% 1. Create a 3x3 matrix and vector
A = [4, 1, 2; 1, 5, 1; 2, 1, 6]
b = [1; 2; 3]

% 2. Solve linear system A \ b
x = A \ b

% 3. Verification: A * x should equal b
residual = A * x - b

% 4. Matrix properties
d = det(A)
r = rank(A)

% 5. Signal generation
t = linspace(0, 2*pi, 10)
signal = sin(t)

% 6. Show workspace
whos
