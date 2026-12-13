"""Small topographic backdrop for the live geographic network map."""
from geo import *
from PIL import Image
from scipy.ndimage import gaussian_filter
r=dem[::6,::6]
y,x=np.gradient(gaussian_filter(r,1.25))
light=np.clip((x+y)*.75,-19,23)
land=np.array([25.,43.,55.])+light[:,:,None]*[.52,.88,1.]+np.sqrt(np.maximum(r,0))[:,:,None]*[.27,.64,.58]
coast=np.where((r>.8)[:,:,None],land,[9.,23.,36.])
Image.fromarray(np.uint8(coast)).save('data/relief.jpg',quality=90)
