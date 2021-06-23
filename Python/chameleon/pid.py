import math

class PID:
    """PID Controller
    """

    def __init__(self, Target=0.0, P=1e-2, I=0.0, D=0.0, Iguard=2.0):
        self.target = Target
        self.Kp = P
        self.Ki = I
        self.Kd = D
        self.Iguard = Iguard
        self.clear()

    @property
    def Target(self):
        return self.target

    @Target.setter
    def Target(self, t):
        self.target = t

    @property
    def p(self):
        return self.Kp

    @p.setter
    def p(self, g):
        self.Kp = g

    @property
    def i(self):
        return self.Ki

    @i.setter
    def i(self, g):
        self.Ki = g

    @property
    def ilimit(self):
        return self.Iguard

    @ilimit.setter
    def i(self, g):
        self.Iguard = g
    
    @property
    def d(self):
        return self.Kd

    @d.setter
    def d(self, g):
        self.Kd = g

    def clear(self):
        self.ITerm = 0.0
        self.last_error = 0.0
        self.output = 0.0

    def update(self, x):
        error = self.target - x
        delta_error = error - self.last_error
        self.PTerm = self.Kp * error
        self.ITerm += error
        if (self.ITerm < -self.Iguard):
            self.ITerm = -self.Iguard
        elif (self.ITerm > self.Iguard):
            self.ITerm = self.Iguard
        self.DTerm = delta_error
        self.last_error = error
        self.output = self.PTerm + (self.Ki * self.ITerm) + (self.Kd * self.DTerm)
    

