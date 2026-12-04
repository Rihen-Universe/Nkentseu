---
titre: Archviz, matching a model to an image
resume: Recover the camera of a reference image, place each object where the image shows it, then judge the render against the image with a numeric criterion that can fail.
ordre: 40
cles: archviz camera match photo render criterion footprint chamfer counter-test
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

When a client hands over images (photos or synthetic images) and asks for "the same thing, down to the smallest detail", the model is built in three steps: recover the camera of each image, place each object where the image shows it, then compare the render to the image with numbers. The tools are Python scripts that need nothing but Pillow; they live with the project (first project: the pool courtyard of the 30/11/2026 images).

## 1. Recovering the camera

`cameras.py` fits the position, heading, focal length and vertical principal point of a camera to points marked on the image (pool corners, ladder, spillway) whose dimensions come from the plan. It is a hand-written bundle adjustment (Levenberg-Marquardt); it reports the mean and maximum reprojection error and the covariance of each parameter.

A synthetic image often has no SINGLE perspective: each object is drawn from its own eye. Leaving the dimensions free then gives absurd sizes. The plan dimensions are fixed, the camera is fitted on them, and the remaining error is written down object by object.

## 2. Placing objects where the image shows them

What has no dimension on the plan (tables, chairs, umbrellas, planting) is placed from the image:

- **by ray**: the pixel at the foot of an object, read on the image, is cast through the camera down to the ground;
- **by grid search**: the whole object is projected, and its position is searched (10 cm steps, then 2 cm) so that its projected box lands on the box read on the image. The **footprint** is matched (the bottom middle of the box, the feet on the ground), not the size: objects keep their real dimensions.

## 3. The photo | render criterion

`critere.py <root> <view> <photo> <zones.json> [--rendu <cropped render>] [--geo <folder>]` measures:

| Measure | How | Threshold |
|---|---|---|
| Placement | footprint gap between the model's projected box and the image box | 12 px for what is placed from the image, the camera's accuracy for what is placed from the plan |
| Scale | projected height / height on the image | written, outside the verdict |
| Edges | symmetric chamfer distance between image edges and render edges, inside each object's box | per view |
| Colour | Delta E 1976 between the means of marked zones | per view |
| Water | overlap (IoU) of the turquoise masks | per view |

The verdict is GREEN when every measure is under its threshold, RED otherwise, with the list of faulty objects. A measure can be marked "diagnostic": written, outside the verdict, with its reason (for instance a table top that the image shows from another eye than the rest).

## 4. The counter-test

A criterion that cannot fail proves nothing. The model generator accepts a mutation (`chaise20`: a chair moved 20 cm away from its table) written next to the nominal model; the criterion run on the mutation must turn red. On view A of the courtyard: 3.4 px nominal, 30.1 px mutated, verdict RED.
