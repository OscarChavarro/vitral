use crate::java::lang::IllegalArgumentException;

/// Emulation of `java.nio.Buffer`: a sequence of `capacity` elements, with the index of
/// the next one to be read or written (`position`) and the index of the first one that
/// should not be (`limit`), where 0 <= position <= limit <= capacity.
///
/// Deviation from Java: there is no mark.
pub struct Buffer {
    positionIndex: i32,
    limitIndex: i32,
    capacityCount: i32,
}

impl Buffer {
    /// Internal to its subclasses.
    pub fn _new(capacity: i32) -> Buffer {
        Buffer {
            positionIndex: 0,
            limitIndex: capacity,
            capacityCount: capacity,
        }
    }

    pub fn capacity(&self) -> i32 {
        self.capacityCount
    }

    pub fn position(&self) -> i32 {
        self.positionIndex
    }

    /// Gives an exception when the position is negative or after the limit.
    pub fn position_int(&mut self, newPosition: i32) -> Result<&mut Buffer, IllegalArgumentException> {
        if newPosition > self.limitIndex {
            return Err(IllegalArgumentException::new(format!(
                "newPosition > limit: ({newPosition} > {})",
                self.limitIndex
            )));
        }
        if newPosition < 0 {
            return Err(IllegalArgumentException::new(format!(
                "newPosition < 0: ({newPosition} < 0)"
            )));
        }
        self.positionIndex = newPosition;
        Ok(self)
    }

    pub fn limit(&self) -> i32 {
        self.limitIndex
    }

    /// Changes the limit; a position after it goes to it. Gives an exception when it is
    /// negative or after the capacity.
    pub fn limit_int(&mut self, newLimit: i32) -> Result<&mut Buffer, IllegalArgumentException> {
        if newLimit > self.capacityCount {
            return Err(IllegalArgumentException::new(format!(
                "newLimit > capacity: ({newLimit} > {})",
                self.capacityCount
            )));
        }
        if newLimit < 0 {
            return Err(IllegalArgumentException::new(format!("newLimit < 0: ({newLimit} < 0)")));
        }
        self.limitIndex = newLimit;
        self.positionIndex = self.positionIndex.min(newLimit);
        Ok(self)
    }

    /// Position 0 and limit at the capacity, to fill the buffer.
    pub fn clear(&mut self) -> &mut Buffer {
        self.positionIndex = 0;
        self.limitIndex = self.capacityCount;
        self
    }

    /// Limit at the position and position 0, to read what was written.
    pub fn flip(&mut self) -> &mut Buffer {
        self.limitIndex = self.positionIndex;
        self.positionIndex = 0;
        self
    }

    pub fn remaining(&self) -> i32 {
        self.limitIndex - self.positionIndex
    }

    pub fn hasRemaining(&self) -> bool {
        self.positionIndex < self.limitIndex
    }
}
