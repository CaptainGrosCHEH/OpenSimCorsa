## LOD (Level of detail)  

Level of detail is commonly used in 3D graphics to increase performance by applying less detailed models to distant objects. 

In Speed Dreams, there is a value called LOD factor which is the height of 1 meter object in pixels. The bigger LOD factor value is - the object is closer to the camera.

The value of LOD factor until which a certain LOD model is displayed is defined by threshold.

So, LOD 0 (the most detailed model) has to have the biggest threshold, the least detailed has to have the lowest threshold.

After the lowest threshold, the model is not drawn.

Example:

```
<section name="Ranges">
	<section name="1">
		<attnum name="threshold" val="100.0"/>
		<attstr name="car" val="sc-lynx-220.acc"/>
		<attstr name="wheels" val="yes"/>
	</section>
	<section name="2">
		<attnum name="threshold" val="50.0"/>
		<attstr name="car" val="sc-lynx-220-lod1.acc"/>
		<attstr name="wheels" val="yes"/>
	</section>
	<section name="3">
		<attnum name="threshold" val="25.0"/>
		<attstr name="car" val="sc-lynx-220-lod2.acc"/>
		<attstr name="wheels" val="yes"/>
	</section>
	<section name="4">
		<attnum name="threshold" val="0.0"/>
		<attstr name="car" val="sc-lynx-220-lod3.acc"/>
		<attstr name="wheels" val="yes"/>
	</section>
</section>
```

Property `wheels` is supported only by SsgGraph. Defines if the wheels have to be drawn for a car.