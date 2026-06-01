from pydantic import BaseModel
from typing import List

class SuccessResponse(BaseModel):
    Success: bool


class GPSSensor(BaseModel):
    location: List[float]
