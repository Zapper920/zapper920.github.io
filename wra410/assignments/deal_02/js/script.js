import * as THREE from 'https://cdn.jsdelivr.net/npm/three@0.180.0/build/three.module.js';

const scene = new THREE.Scene();

scene.background = new THREE.Color('white');

const camera = new THREE.PerspectiveCamera(
    75,
    window.innerWidth / window.innerHeight,
    0.1,
    1000
);

camera.position.z = 5;

const renderer = new THREE.WebGLRenderer();
renderer.setSize(window.innerWidth, window.innerHeight);

document.body.appendChild(renderer.domElement);

const lightColor = 0xFFFFFF;
const lightIntensity = 1;
const light = new THREE.AmbientLight(lightColor, lightIntensity);
scene.add(light);

const directionalLightColor = 0xFFFFFF;
const directionalLightIntensity = 2;
const directionalLightLight = new THREE.DirectionalLight(directionalLightColor, directionalLightIntensity);
directionalLightLight.position.set(10, 10, 10);
directionalLightLight.target.position.set(0, 0, 0);
scene.add(directionalLightLight);
scene.add(directionalLightLight.target);

const geometry = new THREE.BoxGeometry(2, 2, 2);

const material = new THREE.MeshPhongMaterial({
    color: 0x00ff00,
	flatShading: true
});

const cube = new THREE.Mesh(geometry, material);
scene.add(cube);

// var intersects = THREE.raycaster.intersectObject(scene, true);

// if (intersects.length > 0) {
	
//     var object = intersects[0].object;

//     object.material.color.set( Math.random() * 0xffffff );

// }

function animate() {
    requestAnimationFrame(animate);

    cube.rotation.x += THREE.MathUtils.degToRad(0.5);
    cube.rotation.y += THREE.MathUtils.degToRad(0.5);

    renderer.render(scene, camera);
}

animate();