1. What does the every gate have in common? Whats the one piece of information you'd need to even say which gate it is?
 Ans : Name of the gate , specifically the letters in them h, x, cx, rz, swap, etc.

2. How many qubits does a gate act on? 
Ans: the first two gates could act on only 1 qubit, the others could act on either 2 or more (3).

3. Which gates carry an extra number and which don't?
Ans: rz , most probably Rotation Z Gate has an extra number denoting the angle of the rotated superposition or the angle at which the light is struck to the qubit or the proton if I am not wrong. Only few predefined gates have to have angles in them. One gate cannot have more than one angle because then it was mean there are more than one sources of light. I am not sure about the U3 gate.

4. What's special about measure?
Ans: It creates classical bits, so when the superposition of the qubits are froze at an instant and then calculated, the values need to be stored somewhere. The classical bits help store the values so that we can easily retain the information. So, the gate doesn't need to know that, some other function would work to store those values in the classical bits.

5. Does order matter in cx q[0]. q[1]?
Ans: 100% The order matters in the CX Gate as it is probably a CNOT gate which is conditionally inverse gate. the order matters to determine whose condition is being considered. Whats struct? and whats control? does CX mean Controlled-X gate?
